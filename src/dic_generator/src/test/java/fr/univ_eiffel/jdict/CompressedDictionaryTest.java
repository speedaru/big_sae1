package fr.univ_eiffel.jdict;

import fr.univ_eiffel.DictionaryMaker;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import javax.xml.stream.XMLStreamException;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;
import java.util.Map;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

class CompressedDictionaryTest {
    @TempDir
    Path dir;

    private Path definitions(String name) {
        return dir.resolve(name + ".dict");
    }

    private Path index(String name) {
        return dir.resolve(name + ".index");
    }

    private void build(String name, EntryCodec codec) throws IOException, XMLStreamException {
        try (InputStream in = getClass().getResourceAsStream("/wiktionary_sample.xml")) {
            new DictionaryMaker("fr", new FrenchWiktionaryParser(), codec).build(in, definitions(name), index(name));
        }
    }

    @Test
    void headerAnnouncesTheCompression() throws IOException, XMLStreamException {
        build("compressed", new CompressedEntryCodec(new JsonEntryCodec()));
        build("plain", new JsonEntryCodec());

        Map<String, String> header = DefinitionsHeader.read(definitions("compressed"));
        assertEquals("zlib", header.get("compression"));
        assertEquals("fr", header.get("language"));
        assertNull(DefinitionsHeader.read(definitions("plain")).get("compression"));
    }

    @Test
    void readerPicksTheCodecFromTheHeader() throws IOException, XMLStreamException {
        build("compressed", new CompressedEntryCodec(new JsonEntryCodec()));
        build("plain", new JsonEntryCodec());

        for (String name : List.of("compressed", "plain")) {
            try (DictionaryReader reader = DictionaryReader.open(definitions(name), index(name))) {
                List<DictionaryEntry> found = new DictionarySearcher(reader).search("plage");
                assertEquals(1, found.size());
                assertEquals("plage", found.get(0).title());
                assertTrue(found.get(0).definitions().containsKey("nom"));
            }
        }
    }

    @Test
    void compressedFileIsSmaller() throws IOException, XMLStreamException {
        build("compressed", new CompressedEntryCodec(new JsonEntryCodec()));
        build("plain", new JsonEntryCodec());

        assertTrue(Files.size(definitions("compressed")) < Files.size(definitions("plain")));
    }

    @Test
    void searcherCommandWorksWithAndWithoutThePrefix() throws IOException, XMLStreamException {
        build("compressed", new CompressedEntryCodec(new JsonEntryCodec()));
        String base = dir.resolve("compressed").toString();

        for (String argument : List.of(base, "compressed:" + base)) {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            int code = DictionarySearcher.run(new String[] {argument, "chat"},
                    new PrintStream(out, true, StandardCharsets.UTF_8), System.err);

            assertEquals(0, code);
            assertTrue(out.toString(StandardCharsets.UTF_8).startsWith("{\"title\":\"chat\""));
        }
    }

    @Test
    void sameEntriesWhateverTheCompression() throws IOException, XMLStreamException {
        build("compressed", new CompressedEntryCodec(new JsonEntryCodec()));
        build("plain", new JsonEntryCodec());

        try (DictionaryReader compressed = DictionaryReader.open(definitions("compressed"), index("compressed"));
             DictionaryReader plain = DictionaryReader.open(definitions("plain"), index("plain"))) {
            assertEquals(plain.count(), compressed.count());
            for (int i = 0; i < plain.count(); i++) {
                assertEquals(plain.get(i), compressed.get(i));
            }
        }
    }
}
