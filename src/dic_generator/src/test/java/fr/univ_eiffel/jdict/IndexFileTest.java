package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.List;

import static org.junit.jupiter.api.Assertions.assertArrayEquals;
import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

class IndexFileTest {
    @TempDir
    Path dir;

    @Test
    void writesTheBytesOfTheSubjectExample() throws IOException {
        Path file = dir.resolve("definitions.index");
        new IndexWriter().write(file, List.of(new IndexEntry(515, 1100), new IndexEntry(0, 514)));

        byte[] expected = {
                'D', 'I', 'C', 'T', 'I', 'N', 'D', 'X',
                0x00, 0x00, 0x02, 0x03, 0x00, 0x00, 0x04, 0x4C,
                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x02
        };
        assertArrayEquals(expected, Files.readAllBytes(file));
    }

    @Test
    void readsBackWhatWasWritten() throws IOException {
        Path file = dir.resolve("definitions.index");
        List<IndexEntry> entries = List.of(new IndexEntry(0, 10), new IndexEntry(11, 99), new IndexEntry(100, 100_000));
        new IndexWriter().write(file, entries);

        try (IndexReader reader = new IndexReader(file)) {
            assertEquals(3, reader.count());
            for (int i = 0; i < entries.size(); i++) {
                assertEquals(entries.get(i), reader.get(i));
            }
        }
    }

    @Test
    void emptyIndexHasNoEntries() throws IOException {
        Path file = dir.resolve("empty.index");
        new IndexWriter().write(file, List.of());

        try (IndexReader reader = new IndexReader(file)) {
            assertEquals(0, reader.count());
        }
    }

    @Test
    void getOutsideTheIndexFails() throws IOException {
        Path file = dir.resolve("definitions.index");
        new IndexWriter().write(file, List.of(new IndexEntry(0, 1)));

        try (IndexReader reader = new IndexReader(file)) {
            assertThrows(IndexOutOfBoundsException.class, () -> reader.get(1));
            assertThrows(IndexOutOfBoundsException.class, () -> reader.get(-1));
        }
    }

    @Test
    void rejectsAFileWithoutTheHeader() throws IOException {
        Path file = dir.resolve("bad.index");
        Files.write(file, "NOTINDEX".getBytes(StandardCharsets.US_ASCII));

        assertThrows(IOException.class, () -> new IndexReader(file));
    }

    @Test
    void rejectsATooShortFile() throws IOException {
        Path file = dir.resolve("short.index");
        Files.write(file, "DICT".getBytes(StandardCharsets.US_ASCII));

        assertThrows(IOException.class, () -> new IndexReader(file));
    }

    @Test
    void rejectsATruncatedEntry() throws IOException {
        Path file = dir.resolve("truncated.index");
        byte[] bytes = Arrays.copyOf("DICTINDX".getBytes(StandardCharsets.US_ASCII), 12);
        Files.write(file, bytes);

        assertThrows(IOException.class, () -> new IndexReader(file));
    }
}
