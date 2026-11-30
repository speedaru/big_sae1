package fr.univ_eiffel.jdict;

import java.io.BufferedOutputStream;
import java.io.BufferedReader;
import java.io.IOException;
import java.io.PrintStream;
import java.nio.charset.MalformedInputException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.NoSuchFileException;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;

// adds to a word list the weights found in a text, in the dictionary format of the game engine
public final class WordWeightMaker {
    // one word per line
    static List<String> readWords(Path file) throws IOException {
        List<String> words = new ArrayList<>();
        for (String line : Files.readAllLines(file, StandardCharsets.UTF_8)) {
            if (line.isBlank() || line.startsWith("#") || line.startsWith(" ")) {
                continue;
            }

            int space = line.indexOf(' ');
            words.add(space < 0 ? line : line.substring(0, space));
        }
        return words;
    }

    private static void count(CorpusCounter counter, Path corpus) throws IOException {
        try (BufferedReader reader = Files.newBufferedReader(corpus, StandardCharsets.UTF_8)) {
            String line;
            while ((line = reader.readLine()) != null) {
                counter.addLine(line);
            }
        }
        catch (MalformedInputException e) {
            throw new IOException(corpus + " is not UTF-8 text", e);
        }
    }

    // java fr.univ_eiffel.jdict.WordWeightMaker words.txt corpus.txt [corpus2.txt ...] > dico.txt
    static int run(String[] args, PrintStream out, PrintStream err) {
        if (args.length < 2) {
            err.println("usage: WordWeightMaker <words file> <corpus file> [<corpus file> ...]");
            return 1;
        }

        try {
            List<String> words = readWords(Path.of(args[0]));
            CorpusCounter counter = new CorpusCounter(new HashSet<>(words));
            for (int i = 1; i < args.length; i++) {
                count(counter, Path.of(args[i]));
            }

            if (counter.highestCount() == 0) {
                err.println("no word of the list appears in the corpus");
                return 1;
            }

            WeightPolicy policy = new RarityWeightPolicy();
            for (String word : words) {
                double weight = policy.weight(counter.count(word), counter.highestCount());
                // the engine needs a decimal point whatever the language of the computer
                out.print(word + " " + String.format(Locale.ROOT, "%.2f", weight) + "\n");
            }
            out.flush();

            err.println(counter.seenWords() + " of the " + words.size() + " words appear in the corpus");
            return 0;
        }
        catch (NoSuchFileException e) {
            err.println("error: no such file: " + e.getMessage());
            return 1;
        }
        catch (IOException e) {
            err.println("error: " + e.getMessage());
            return 1;
        }
    }

    public static void main(String[] args) {
        PrintStream out = new PrintStream(new BufferedOutputStream(System.out, 1 << 16), false, StandardCharsets.UTF_8);
        System.exit(run(args, out, System.err));
    }
}
