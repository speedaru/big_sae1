package fr.univ_eiffel.jdict;

import java.io.IOException;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.function.ToIntFunction;

public final class DictionarySearcher {
    private static final String YAML_PREFIX = "yaml:";

    private final DictionaryReader reader;
    private final TitleOrder order = new TitleOrder();

    public DictionarySearcher(DictionaryReader reader) {
        this.reader = reader;
    }

    public List<DictionaryEntry> search(String query) throws IOException {
        boolean normalizedForm = query.equals(query.toUpperCase(Locale.ROOT));

        ToIntFunction<String> compareToQuery;
        if (normalizedForm) {
            compareToQuery = title -> TitleOrder.sortKey(title).compareTo(query);
        }
        else {
            compareToQuery = title -> order.compare(title, query);
        }

        List<DictionaryEntry> found = new ArrayList<>();
        for (int i = firstNotBefore(compareToQuery); i < reader.count(); i++) {
            DictionaryEntry entry = reader.get(i);
            if (compareToQuery.applyAsInt(entry.title()) != 0) {
                break;
            }
            found.add(entry);
        }
        return found;
    }

    // binary search for the position of the first title that is not before the query
    private int firstNotBefore(ToIntFunction<String> compareToQuery) throws IOException {
        int low = 0;
        int high = reader.count();

        while (low < high) {
            int middle = (low + high) / 2;
            if (compareToQuery.applyAsInt(reader.get(middle).title()) < 0) {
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
            return 1;
        }

        String query = args[1];
        OutputFormat format = OutputFormat.JSON;
        if (query.startsWith(YAML_PREFIX)) {
            format = OutputFormat.YAML;
            query = query.substring(YAML_PREFIX.length());
        }

        Path definitionsFile = Path.of(args[0] + ".dict");
        Path indexFile = Path.of(args[0] + ".index");

        try (DictionaryReader reader = new DictionaryReader(definitionsFile, indexFile, new JsonEntryCodec())) {
            List<DictionaryEntry> entries = new DictionarySearcher(reader).search(query);
            if (entries.isEmpty()) {
                err.println("no definition found for " + query);
                return 1;
            }

            EntryFormatter formatter = new EntryFormatter();
            for (DictionaryEntry entry : entries) {
                out.println(formatter.format(entry, format));
            }
            return 0;
        }
        catch (IOException e) {
            err.println("error: " + e.getMessage());
            return 1;
        }
    }

    public static void main(String[] args) {
        PrintStream out = new PrintStream(System.out, true, StandardCharsets.UTF_8);
        System.exit(run(args, out, System.err));
    }
}
