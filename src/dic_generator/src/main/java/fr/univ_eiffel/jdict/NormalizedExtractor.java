package fr.univ_eiffel.jdict;

import module java.base;

// extract the sorted words in the dictionary for the game engine
public final class NormalizedExtractor {
    private final Language language;

    public NormalizedExtractor(Language language) {
        this.language = Objects.requireNonNull(language);
    }

    public TreeSet<String> extract(DictionaryReader reader, Set<String> wordTypes) throws IOException {
        var words = new TreeSet<String>();

        for (int i = 0; i < reader.count(); i++) {
            DictionaryEntry entry = reader.get(i);
            if (!hasOneOfTheTypes(entry, wordTypes) || isAllCaps(entry.title()) || onlyAbbreviations(entry)) {
                continue;
            }

            String word = normalizedForm(entry.title());
            if (word != null) {
                words.add(word);
            }
        }
        return words;
    }

    // PRM, SNCF: acronyms are written in capitals, but their definitions rarely say so
    private static boolean isAllCaps(String title) {
        int letters = 0;
        for (int i = 0; i < title.length(); i++) {
            char ch = title.charAt(i);
            if (Character.isLowerCase(ch)) {
                return false;
            }
            if (Character.isUpperCase(ch)) {
                letters++;
            }
        }
        return letters >= 2;
    }

    private boolean onlyAbbreviations(DictionaryEntry entry) {
        for (var definitions : entry.definitions().values()) {
            for (String definition : definitions) {
                if (!language.isAbbreviation(definition)) {
                    return false;
                }
            }
        }
        return true;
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
        DictionaryName name = DictionaryName.parse(args[0]);

        try (DictionaryReader reader = DictionaryReader.open(name.definitionsFile(), name.indexFile())) {
            Language language = Language.fromCode(DefinitionsHeader.read(name.definitionsFile()).language());

            for (String word : new NormalizedExtractor(language).extract(reader, wordTypes)) {
                out.print(word + "\n");
            }
            out.flush();
            return 0;
        }
        catch (IOException | IllegalArgumentException e) {
            err.println("error: " + e.getMessage());
            return 1;
        }
    }

    public static void main(String[] args) {
        PrintStream out = new PrintStream(new BufferedOutputStream(System.out, 1 << 16), false, StandardCharsets.UTF_8);
        System.exit(run(args, out, System.err));
    }
}
