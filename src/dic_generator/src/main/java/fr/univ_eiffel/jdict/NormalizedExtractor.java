package fr.univ_eiffel.jdict;

import java.io.BufferedOutputStream;
import java.io.IOException;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.HashSet;
import java.util.Set;
import java.util.SortedSet;
import java.util.TreeSet;

// extract the sorted words in the dictionary for the game engine
public final class NormalizedExtractor {
    public SortedSet<String> extract(DictionaryReader reader, Set<String> wordTypes) throws IOException {
        SortedSet<String> words = new TreeSet<>();

        for (int i = 0; i < reader.count(); i++) {
            DictionaryEntry entry = reader.get(i);
            if (!hasOneOfTheTypes(entry, wordTypes)) {
                continue;
            }

            String word = normalizedForm(entry.title());
            if (word != null) {
                words.add(word);
            }
        }
        return words;
    }

    private static boolean hasOneOfTheTypes(DictionaryEntry entry, Set<String> wordTypes) {
        if (wordTypes.isEmpty()) {
            return true;
        }

        for (String type : entry.definitions().keySet()) {
            if (wordTypes.contains(type)) {
                return true;
            }
        }
        return false;
    }

    // null for invalid words
    private static String normalizedForm(String title) {
        return WordNormalizer.normalize(TitleOrder.sortKey(title));
    }

    static Set<String> parseTypes(String types) {
        Set<String> result = new HashSet<>();
        for (String type : types.split(",")) {
            if (!type.isBlank()) {
                result.add(type.trim());
            }
        }
        return result;
    }

    // java fr.univ_eiffel.jdict.NormalizedExtractor definitions > words.txt
    // java fr.univ_eiffel.jdict.NormalizedExtractor definitions "nom propre,adjectif" > words.txt
    static int run(String[] args, PrintStream out, PrintStream err) {
        if (args.length < 1 || args.length > 2) {
            err.println("usage: NormalizedExtractor <definitions name> [type1,type2,...]");
            return 1;
        }

        Set<String> wordTypes = args.length == 2 ? parseTypes(args[1]) : Set.of();
        Path definitionsFile = Path.of(args[0] + ".dict");
        Path indexFile = Path.of(args[0] + ".index");

        try (DictionaryReader reader = new DictionaryReader(definitionsFile, indexFile, new JsonEntryCodec())) {
            for (String word : new NormalizedExtractor().extract(reader, wordTypes)) {
                out.print(word + "\n");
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
        PrintStream out = new PrintStream(new BufferedOutputStream(System.out, 1 << 16), false, StandardCharsets.UTF_8);
        System.exit(run(args, out, System.err));
    }
}
