package fr.univ_eiffel.jdict;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Locale;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

class WordWeightMakerTest {
    @TempDir
    Path dir;

    private final ByteArrayOutputStream outBytes = new ByteArrayOutputStream();
    private final ByteArrayOutputStream errBytes = new ByteArrayOutputStream();

    private int run(String... args) {
        return WordWeightMaker.run(args, new PrintStream(outBytes, true, StandardCharsets.UTF_8),
                new PrintStream(errBytes, true, StandardCharsets.UTF_8));
    }

    private String file(String name, String content) throws IOException {
        Path path = dir.resolve(name);
        Files.writeString(path, content);
        return path.toString();
    }

    private String output() {
        return outBytes.toString(StandardCharsets.UTF_8);
    }

    @Test
    void writesEveryWordWithItsWeightInTheOrderOfTheList() throws IOException {
        String words = file("words.txt", "CHAT\nDE\nZEUGME\n");
        String corpus = file("corpus.txt", "de de de\nle chat de Paris\n");

        assertEquals(0, run(words, corpus));
        // DE appears 4 times, CHAT once, ZEUGME never
        assertEquals("CHAT 1.57\nDE 1.00\nZEUGME 2.00\n", output());
    }

    @Test
    void addsUpSeveralCorpusFiles() throws IOException {
        String words = file("words.txt", "A\nB\n");

        assertEquals(0, run(words, file("one.txt", "a b"), file("two.txt", "b")));
        assertEquals("A 1.37\nB 1.00\n", output());
    }

    @Test
    void usesADecimalPointOnAFrenchComputer() throws IOException {
        Locale previous = Locale.getDefault();
        try {
            Locale.setDefault(Locale.FRANCE);
            assertEquals(0, run(file("words.txt", "CHAT\n"), file("corpus.txt", "chat")));
            assertEquals("CHAT 1.00\n", output());
        }
        finally {
            Locale.setDefault(previous);
        }
    }

    @Test
    void ignoresCommentsAndOldWeightsOfTheList() throws IOException {
        String words = file("words.txt", "# words\n\nCHAT 9.0\n");

        assertEquals(0, run(words, file("corpus.txt", "chat")));
        assertEquals("CHAT 1.00\n", output());
    }

    @Test
    void failsWhenNoWordIsInTheCorpus() throws IOException {
        assertEquals(1, run(file("words.txt", "CHAT\n"), file("corpus.txt", "chien")));
        assertEquals("", output());
    }

    @Test
    void failsOnBadArgumentsAndMissingFiles() throws IOException {
        assertEquals(1, run());
        assertEquals(1, run(file("words.txt", "CHAT\n"), dir.resolve("missing.txt").toString()));
        assertTrue(errBytes.toString(StandardCharsets.UTF_8).contains("missing.txt"));
    }

    @Test
    void rejectsACorpusThatIsNotUtf8() throws IOException {
        Path corpus = dir.resolve("latin1.txt");
        Files.write(corpus, "été".getBytes(StandardCharsets.ISO_8859_1));

        assertEquals(1, run(file("words.txt", "ETE\n"), corpus.toString()));
        assertTrue(errBytes.toString(StandardCharsets.UTF_8).contains("not UTF-8"));
    }
}
