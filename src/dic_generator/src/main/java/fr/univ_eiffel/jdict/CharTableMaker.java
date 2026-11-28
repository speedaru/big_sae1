package fr.univ_eiffel.jdict;

import java.io.BufferedOutputStream;
import java.io.IOException;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.Map;
import java.util.SortedMap;
import java.util.TreeMap;

// letter frequencies of a dictionary in the file format of the game engine
public final class CharTableMaker {
    static final double DEFAULT_DIGRAM_THRESHOLD = 0.9;
    static final long DEFAULT_MIN_OCCURRENCES = 100;
    private static final int TOTAL_WEIGHT = 10_000;

    private final double digramThreshold;
    private final long minOccurrences;

    public CharTableMaker(double digramThreshold, long minOccurrences) {
        this.digramThreshold = digramThreshold;
        this.minOccurrences = minOccurrences;
    }

    public CharTableMaker() {
        this(DEFAULT_DIGRAM_THRESHOLD, DEFAULT_MIN_OCCURRENCES);
    }

    // titles and definitions of every entry
    public LetterCounter count(DictionaryReader reader) throws IOException {
        LetterCounter counter = new LetterCounter();

        for (int i = 0; i < reader.count(); i++) {
            DictionaryEntry entry = reader.get(i);
            counter.add(entry.title());
            for (var definitions : entry.definitions().values()) {
                for (String definition : definitions) {
                    counter.add(MarkupStripper.plainText(definition));
                }
            }
        }
        return counter;
    }

    // grid cell to a positive weight
    public SortedMap<String, Integer> weights(LetterCounter counter) {
        SortedMap<String, Long> cells = new TreeMap<>();
        for (char letter = 'A'; letter <= 'Z'; letter++) {
            cells.put(String.valueOf(letter), counter.count(letter));
        }

        for (char first = 'A'; first <= 'Z'; first++) {
            char second = mostFrequentFollower(counter, first);
            if (second == 0) {
                continue;
            }

            // a digram is one cell
            long digramCount = counter.pairCount(first, second);
            cells.merge("" + first + second, digramCount, Long::sum);
            cells.merge(String.valueOf(first), -digramCount, Long::sum);
            cells.merge(String.valueOf(second), -digramCount, Long::sum);
        }

        long total = 0;
        for (long count : cells.values()) {
            total += Math.max(count, 0);
        }

        SortedMap<String, Integer> weights = new TreeMap<>();
        for (Map.Entry<String, Long> cell : cells.entrySet()) {
            if (cell.getValue() > 0) {
                long weight = Math.round((double) cell.getValue() * TOTAL_WEIGHT / total);
                weights.put(cell.getKey(), (int) Math.max(weight, 1));
            }
        }
        return weights;
    }

    private char mostFrequentFollower(LetterCounter counter, char letter) {
        long occurrences = counter.count(letter);
        if (occurrences == 0 || occurrences < minOccurrences) {
            return 0;
        }

        char best = 0;
        long bestCount = 0;
        for (char other = 'A'; other <= 'Z'; other++) {
            if (counter.pairCount(letter, other) > bestCount) {
                best = other;
                bestCount = counter.pairCount(letter, other);
            }
        }

        if (bestCount >= digramThreshold * occurrences) {
            return best;
        }
        return 0;
    }

    // java fr.univ_eiffel.jdict.CharTableMaker definitions > chartable.txt
    static int run(String[] args, PrintStream out, PrintStream err) {
        if (args.length != 1) {
            err.println("usage: CharTableMaker <definitions name>");
            return 1;
        }

        Path definitionsFile = Path.of(args[0] + ".dict");
        Path indexFile = Path.of(args[0] + ".index");

        try (DictionaryReader reader = new DictionaryReader(definitionsFile, indexFile, new JsonEntryCodec())) {
            CharTableMaker maker = new CharTableMaker();
            SortedMap<String, Integer> weights = maker.weights(maker.count(reader));
            if (weights.isEmpty()) {
                err.println("no letters found in the dictionary");
                return 1;
            }

            out.print("# LETTERS WEIGHT\n");
            for (Map.Entry<String, Integer> cell : weights.entrySet()) {
                out.print(cell.getKey() + " " + cell.getValue() + "\n");
            }
            out.flush();
            return 0;
        }
        catch (IOException e) {
            err.println("error: " + e.getMessage());
            return 1;
        }
    }

    public static void main(String[] args) {
        PrintStream out = new PrintStream(new BufferedOutputStream(System.out), false, StandardCharsets.UTF_8);
        System.exit(run(args, out, System.err));
    }
}
