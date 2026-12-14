package fr.univ_eiffel.jdict;

import module java.base;

public final class DictionarySearcher {
    private static final String YAML_PREFIX = "yaml:";
    // the exit codes of dictionnary_lookup in the engine
    private static final int FOUND = 0;
    private static final int IS_PREFIX = 1;
    private static final int NOT_FOUND = 2;
    private static final int BAD_ARGUMENTS = 254;
    private static final int FILE_ERROR = 255;

    private final DictionaryReader reader;
    private final TitleOrder order = new TitleOrder();

    public DictionarySearcher(DictionaryReader reader) {
        this.reader = Objects.requireNonNull(reader);
    }

    // an uppercase query is a normalized form, it matches every title with that form
    private static boolean isNormalizedForm(String query) {
        return query.equals(query.toUpperCase(Locale.ROOT));
    }

    private int compareToQuery(String title, String query, boolean normalizedForm) {
        if (normalizedForm) {
            return TitleOrder.sortKey(title).compareTo(query);
        }
        return order.compare(title, query);
    }

    public List<DictionaryEntry> search(String query) throws IOException {
        boolean normalizedForm = isNormalizedForm(query);

        var found = new ArrayList<DictionaryEntry>();
        for (int i = firstNotBefore(query, normalizedForm); i < reader.count(); i++) {
            DictionaryEntry entry = reader.get(i);
            if (compareToQuery(entry.title(), query, normalizedForm) != 0) {
                break;
            }
            found.add(entry);
        }
        return found;
    }

    // true when some title starts with the query
    public boolean isPrefix(String query) throws IOException {
        if (query.isEmpty()) {
            return false;
        }

        boolean normalizedForm = isNormalizedForm(query);
        String key = TitleOrder.sortKey(query);

        // the titles whose key starts with the same letters follow each other
        for (int i = firstNotBefore(key, true); i < reader.count(); i++) {
            String title = reader.get(i).title();
            if (!TitleOrder.sortKey(title).startsWith(key)) {
                break;
            }
            if (normalizedForm || title.startsWith(query)) {
                return true;
            }
        }
        return false;
    }

    // binary search for the position of the first title that is not before the query
    private int firstNotBefore(String query, boolean normalizedForm) throws IOException {
        int low = 0;
        int high = reader.count();

        while (low < high) {
            int middle = (low + high) / 2;
            if (compareToQuery(reader.get(middle).title(), query, normalizedForm) < 0) {
                low = middle + 1;
            }
            else {
                high = middle;
            }
        }
        return low;
    }

    // java fr.univ_eiffel.jdict.DictionarySearcher definitions congres
    // java fr.univ_eiffel.jdict.DictionarySearcher definitions yaml:CONGRES
    static int run(String[] args, PrintStream out, PrintStream err) {
        if (args.length != 2) {
            err.println("usage: DictionarySearcher <definitions name> [yaml:]<word>");
            return BAD_ARGUMENTS;
        }

        String query = args[1];
        OutputFormat format = OutputFormat.JSON;
        if (query.startsWith(YAML_PREFIX)) {
            format = OutputFormat.YAML;
            query = query.substring(YAML_PREFIX.length());
        }

        DictionaryName name = DictionaryName.parse(args[0]);

        try (DictionaryReader reader = DictionaryReader.open(name.definitionsFile(), name.indexFile())) {
            DictionarySearcher searcher = new DictionarySearcher(reader);
            List<DictionaryEntry> entries = searcher.search(query);
            if (entries.isEmpty()) {
                err.println("no definition found for " + query);
                return searcher.isPrefix(query) ? IS_PREFIX : NOT_FOUND;
            }

            EntryFormatter formatter = new EntryFormatter();
            for (DictionaryEntry entry : entries) {
                out.println(formatter.format(entry, format));
            }
            return FOUND;
        }
        catch (IOException e) {
            err.println("error: " + e.getMessage());
            return FILE_ERROR;
        }
    }

    public static void main(String[] args) {
        PrintStream out = new PrintStream(System.out, true, StandardCharsets.UTF_8);
        System.exit(run(args, out, System.err));
    }
}
