package fr.univ_eiffel;

import fr.univ_eiffel.jdict.DictionaryEntry;
import fr.univ_eiffel.jdict.FrenchWiktionaryParser;
import fr.univ_eiffel.jdict.IndexEntry;
import fr.univ_eiffel.jdict.IndexReader;
import fr.univ_eiffel.jdict.JsonEntryCodec;
import fr.univ_eiffel.jdict.TitleOrder;
import org.apache.commons.compress.compressors.bzip2.BZip2CompressorInputStream;
import org.apache.commons.compress.compressors.bzip2.BZip2CompressorOutputStream;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import javax.xml.stream.XMLStreamException;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

class DictionaryMakerTest {
    @TempDir
    Path dir;

    private final JsonEntryCodec codec = new JsonEntryCodec();
    private final DictionaryMaker maker = new DictionaryMaker("fr", new FrenchWiktionaryParser(), codec);

    private Path definitions() {
        return dir.resolve("definitions.dict");
    }

    private Path index() {
        return dir.resolve("definitions.index");
    }

    private int buildSample() throws IOException, XMLStreamException {
        try (InputStream in = getClass().getResourceAsStream("/wiktionary_sample.xml")) {
            return maker.build(in, definitions(), index());
        }
    }

    // the entries in index order, read back from the definitions file
    private List<DictionaryEntry> entriesInIndexOrder() throws IOException {
        List<DictionaryEntry> entries = new ArrayList<>();
        try (IndexReader reader = new IndexReader(index());
             RandomAccessFile file = new RandomAccessFile(definitions().toFile(), "r")) {
            for (int i = 0; i < reader.count(); i++) {
                IndexEntry range = reader.get(i);
                byte[] bytes = new byte[range.end() - range.start() + 1];
                file.seek(range.start());
                file.readFully(bytes);
                entries.add(codec.decode(bytes));
            }
        }
        return entries;
    }

    @Test
    void writesOneEntryPerWordOfTheSample() throws IOException, XMLStreamException {
        assertEquals(10, buildSample());

        List<String> lines = Files.readAllLines(definitions(), StandardCharsets.UTF_8);
        assertEquals(11, lines.size());
        assertTrue(lines.get(0).contains("\"language\":\"fr\""));
    }

    @Test
    void theIndexIsSortedLikeTheSubjectSays() throws IOException, XMLStreamException {
        buildSample();

        List<String> titles = entriesInIndexOrder().stream().map(DictionaryEntry::title).toList();
        List<String> sorted = new ArrayList<>(titles);
        sorted.sort(new TitleOrder());

        assertEquals(10, titles.size());
        assertEquals(sorted, titles);

        int congres = titles.indexOf("congres");
        assertEquals(List.of("Congrès", "congres", "congrès"), titles.subList(congres - 1, congres + 2));
    }

    @Test
    void indexedEntriesHoldTheParsedDefinitions() throws IOException, XMLStreamException {
        buildSample();

        DictionaryEntry congres = entriesInIndexOrder().stream()
                .filter(entry -> entry.title().equals("congres")).findFirst().orElseThrow();

        assertEquals(List.of("''Pluriel de'' [[congre#fr|congre]]."), congres.definitions().get("nom"));
    }

    @Test
    void skipsPagesWithoutFrenchDefinitions() throws IOException, XMLStreamException {
        String xml = "<mediawiki>"
                + "<page><title>mot</title><ns>0</ns><revision><text>== {{langue|fr}} ==\n=== {{S|nom|fr}} ===\n# un mot</text></revision></page>"
                + "<page><title>redirect</title><ns>0</ns><revision><text>#REDIRECTION [[mot]]</text></revision></page>"
                + "<page><title>wort</title><ns>0</ns><revision><text>== {{langue|de}} ==\n=== {{S|nom|de}} ===\n# ein Wort</text></revision></page>"
                + "</mediawiki>";

        int count = maker.build(new ByteArrayInputStream(xml.getBytes(StandardCharsets.UTF_8)), definitions(), index());

        assertEquals(1, count);
        assertEquals(List.of("mot"), entriesInIndexOrder().stream().map(DictionaryEntry::title).toList());
    }

    @Test
    void emptyDumpGivesAnEmptyIndex() throws IOException, XMLStreamException {
        int count = maker.build(new ByteArrayInputStream("<mediawiki/>".getBytes(StandardCharsets.UTF_8)), definitions(), index());

        assertEquals(0, count);
        try (IndexReader reader = new IndexReader(index())) {
            assertEquals(0, reader.count());
        }
    }

    @Test
    void buildsFromABzip2Dump() throws IOException, XMLStreamException {
        ByteArrayOutputStream compressed = new ByteArrayOutputStream();
        try (InputStream in = getClass().getResourceAsStream("/wiktionary_sample.xml");
             BZip2CompressorOutputStream out = new BZip2CompressorOutputStream(compressed)) {
            in.transferTo(out);
        }

        int count;
        try (InputStream in = new BZip2CompressorInputStream(new ByteArrayInputStream(compressed.toByteArray()), true)) {
            count = maker.build(in, definitions(), index());
        }

        assertEquals(10, count);
    }
}
