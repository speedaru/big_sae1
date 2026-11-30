package fr.univ_eiffel.jdict;

import fr.univ_eiffel.DictionaryMaker;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import javax.xml.stream.XMLStreamException;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.List;
import java.util.Set;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

class NormalizedExtractorTest {
    @TempDir
    Path dir;

    private final NormalizedExtractor extractor = new NormalizedExtractor(Languages.FRENCH.isAbbreviation());

    private Path definitions() {
        return dir.resolve("definitions.dict");
    }

    private Path index() {
        return dir.resolve("definitions.index");
    }

    private void buildSample() throws IOException, XMLStreamException {
        try (InputStream in = getClass().getResourceAsStream("/wiktionary_sample.xml")) {
            new DictionaryMaker("fr", new FrenchWiktionaryParser(), new JsonEntryCodec()).build(in, definitions(), index());
        }
    }

    // each page is "title:type"
    private void buildFrom(String... pages) throws IOException, XMLStreamException {
        StringBuilder xml = new StringBuilder("<mediawiki>");
        for (String page : pages) {
            String title = page.substring(0, page.indexOf(':'));
            String type = page.substring(page.indexOf(':') + 1);
            xml.append("<page><title>").append(title).append("</title><ns>0</ns><revision><text>")
                    .append("== {{langue|fr}} ==\n=== {{S|").append(type).append("|fr}} ===\n# a definition")
                    .append("</text></revision></page>");
        }
        xml.append("</mediawiki>");

        new DictionaryMaker("fr", new FrenchWiktionaryParser(), new JsonEntryCodec())
                .build(new ByteArrayInputStream(xml.toString().getBytes(StandardCharsets.UTF_8)), definitions(), index());
    }

    // each page is a title and its definitions
    private void buildXml(String[]... pages) throws IOException, XMLStreamException {
        StringBuilder xml = new StringBuilder("<mediawiki>");
        for (String[] page : pages) {
            xml.append("<page><title>").append(page[0]).append("</title><ns>0</ns><revision><text>")
                    .append("== {{langue|fr}} ==\n=== {{S|nom|fr}} ===\n");
            for (int i = 1; i < page.length; i++) {
                xml.append("# ").append(page[i]).append("\n");
            }
            xml.append("</text></revision></page>");
        }
        xml.append("</mediawiki>");

        new DictionaryMaker("fr", new FrenchWiktionaryParser(), new JsonEntryCodec())
                .build(new ByteArrayInputStream(xml.toString().getBytes(StandardCharsets.UTF_8)), definitions(), index());
    }

    private List<String> extract(Set<String> types) throws IOException {
        try (DictionaryReader reader = new DictionaryReader(definitions(), index(), new JsonEntryCodec())) {
            return List.copyOf(extractor.extract(reader, types));
        }
    }

    @Test
    void sampleGivesSortedUpperCaseWordsWithoutDuplicates() throws IOException, XMLStreamException {
        buildSample();

        assertEquals(List.of("AVIONS", "CHAT", "COEUR", "CONGRES", "ETRE", "PARIS", "PLAGE"), extract(Set.of()));
    }

    @Test
    void dropsWordsThatAreNotMadeOfLettersOnly() throws IOException, XMLStreamException {
        buildFrom("peut-être:adverbe", "l'été:nom", "week end:nom", "3d:nom", "chat:nom");

        assertEquals(List.of("CHAT"), extract(Set.of()));
    }

    @Test
    void removesAccentsAndExpandsLigatures() throws IOException, XMLStreamException {
        buildFrom("été:nom", "garçon:nom", "œuf:nom", "naïve:adjectif", "señor:nom", "straße:nom", "Ça:pronom");

        assertEquals(List.of("CA", "ETE", "GARCON", "NAIVE", "OEUF", "SENOR", "STRASSE"), extract(Set.of()));
    }

    @Test
    void sortsTheNormalizedFormsNotTheTitles() throws IOException, XMLStreamException {
        buildFrom("œuf:nom", "oeil:nom", "ouf:nom", "ocre:nom");

        assertEquals(List.of("OCRE", "OEIL", "OEUF", "OUF"), extract(Set.of()));
    }

    @Test
    void dropsEntriesThatAreOnlyAbbreviations() throws IOException, XMLStreamException {
        buildXml(new String[] {"PRM", "{{lexique|télécommunications|fr}} {{sigle|fr}} [[point]]."},
                new String[] {"etc", "{{abréviation|fr}} Et cetera."},
                new String[] {"chat", "Un animal."});

        assertEquals(List.of("CHAT"), extract(Set.of()));
    }

    @Test
    void keepsAnEntryThatHasAnotherMeaning() throws IOException, XMLStreamException {
        buildXml(new String[] {"mat", "{{abréviation|fr}} Matin.", "Sans éclat."});

        assertEquals(List.of("MAT"), extract(Set.of()));
    }

    @Test
    void dropsTheTitlesWrittenInCapitals() throws IOException, XMLStreamException {
        buildFrom("PRM:nom", "SNCF:nom", "Paris:nom propre", "chat:nom", "A:nom", "CD-ROM:nom");

        assertEquals(List.of("A", "CHAT", "PARIS"), extract(Set.of()));
    }

    @Test
    void filtersByWordType() throws IOException, XMLStreamException {
        buildFrom("Paris:nom propre", "chat:nom", "beau:adjectif", "court:verbe");

        assertEquals(List.of("PARIS"), extract(Set.of("nom propre")));
        assertEquals(List.of("BEAU", "PARIS"), extract(Set.of("nom propre", "adjectif")));
        assertEquals(List.of(), extract(Set.of("adverbe")));
    }

    @Test
    void aWordWithSeveralTypesMatchesOneOfThem() throws IOException, XMLStreamException {
        buildSample();

        assertTrue(extract(Set.of("verbe")).contains("ETRE"));
        assertTrue(extract(Set.of("nom")).contains("ETRE"));
        assertFalse(extract(Set.of("nom")).contains("PARIS"));
    }

    @Test
    void parsesTheTypeList() {
        assertEquals(Set.of("nom propre", "adjectif"), NormalizedExtractor.parseTypes("nom propre, adjectif"));
        assertEquals(Set.of("nom"), NormalizedExtractor.parseTypes("nom,,"));
        assertEquals(Set.of(), NormalizedExtractor.parseTypes(""));
    }

    @Test
    void commandPrintsOneWordPerLineWithUnixLineEndings() throws IOException, XMLStreamException {
        buildSample();
        ByteArrayOutputStream outBytes = new ByteArrayOutputStream();
        PrintStream out = new PrintStream(outBytes, true, StandardCharsets.UTF_8);

        int code = NormalizedExtractor.run(new String[] {dir.resolve("definitions").toString()}, out, System.err);

        assertEquals(0, code);
        assertEquals("AVIONS\nCHAT\nCOEUR\nCONGRES\nETRE\nPARIS\nPLAGE\n", outBytes.toString(StandardCharsets.UTF_8));
    }

    @Test
    void commandAppliesTheTypeFilter() throws IOException, XMLStreamException {
        buildSample();
        ByteArrayOutputStream outBytes = new ByteArrayOutputStream();
        PrintStream out = new PrintStream(outBytes, true, StandardCharsets.UTF_8);

        NormalizedExtractor.run(new String[] {dir.resolve("definitions").toString(), "nom propre"}, out, System.err);

        assertEquals("PARIS\n", outBytes.toString(StandardCharsets.UTF_8));
    }

    @Test
    void commandFailsWithoutArgumentsOrFiles() {
        PrintStream silent = new PrintStream(new ByteArrayOutputStream());

        assertEquals(1, NormalizedExtractor.run(new String[] {}, silent, silent));
        assertEquals(1, NormalizedExtractor.run(new String[] {dir.resolve("missing").toString()}, silent, silent));
    }
}
