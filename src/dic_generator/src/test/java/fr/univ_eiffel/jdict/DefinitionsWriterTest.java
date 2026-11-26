package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

import static org.junit.jupiter.api.Assertions.assertEquals;

class DefinitionsWriterTest {
    @TempDir
    Path dir;

    private final JsonEntryCodec codec = new JsonEntryCodec();

    private static Map<String, String> header() {
        Map<String, String> header = new LinkedHashMap<>();
        header.put("description", "definition file");
        header.put("created_on", "20261014T145610Z");
        header.put("language", "fr");
        return header;
    }

    private static DictionaryEntry entry(String title) {
        return new DictionaryEntry(title, Map.of("nom", List.of("définition de " + title)));
    }

    @Test
    void startsWithTheHeaderLine() throws IOException {
        Path file = dir.resolve("d.dict");
        try (DefinitionsWriter writer = new DefinitionsWriter(file, header(), codec)) {
            writer.append(entry("a"));
        }

        String firstLine = Files.readAllLines(file, StandardCharsets.UTF_8).get(0);
        assertEquals("{\"description\":\"definition file\",\"created_on\":\"20261014T145610Z\",\"language\":\"fr\"}", firstLine);
    }

    @Test
    void entriesAreContiguousAndStartAfterTheHeader() throws IOException {
        Path file = dir.resolve("d.dict");
        IndexEntry first;
        IndexEntry second;
        try (DefinitionsWriter writer = new DefinitionsWriter(file, header(), codec)) {
            first = writer.append(entry("chat"));
            second = writer.append(entry("café"));
        }

        int headerLength = Files.readAllLines(file, StandardCharsets.UTF_8).get(0).getBytes(StandardCharsets.UTF_8).length + 1;
        assertEquals(headerLength, first.start());
        assertEquals(first.end() + 1, second.start());
        assertEquals(Files.size(file) - 1, second.end());
    }

    @Test
    void theBytesOfARangeAreTheEntry() throws IOException {
        Path file = dir.resolve("d.dict");
        IndexEntry range;
        try (DefinitionsWriter writer = new DefinitionsWriter(file, header(), codec)) {
            writer.append(entry("chat"));
            range = writer.append(entry("café"));
        }

        try (RandomAccessFile in = new RandomAccessFile(file.toFile(), "r")) {
            byte[] bytes = new byte[range.end() - range.start() + 1];
            in.seek(range.start());
            in.readFully(bytes);

            assertEquals(entry("café"), codec.decode(bytes));
        }
    }
}
