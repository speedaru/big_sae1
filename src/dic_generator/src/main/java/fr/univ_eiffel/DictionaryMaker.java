package fr.univ_eiffel;

import module java.base;

import fr.univ_eiffel.jdict.*;
import org.apache.commons.compress.compressors.bzip2.BZip2CompressorInputStream;

import javax.xml.stream.XMLStreamException;

public final class DictionaryMaker {
    private static final DateTimeFormatter CREATION_DATE = DateTimeFormatter.ofPattern("yyyyMMdd'T'HHmmss'Z'").withZone(ZoneOffset.UTC);

    private record TitledRange(String title, IndexEntry range) { }

    private final Language language;
    private final EntryCodec codec;

    public DictionaryMaker(Language language, EntryCodec codec) {
        this.language = Objects.requireNonNull(language);
        this.codec = Objects.requireNonNull(codec);
    }

    // returns how many words were written
    public int build(InputStream xml, Path definitionsFile, Path indexFile) throws IOException, XMLStreamException {
        var ranges = new ArrayList<TitledRange>();

        try (var writer = new DefinitionsWriter(definitionsFile, header(), codec);
             var dump = new DumpReader(xml)) {
            WikiPage page;
            while ((page = dump.nextPage()) != null) {
                Map<String, List<String>> definitions = language.getParser().parse(page.text());
                if (definitions.isEmpty()) {
                    continue;
                }

                IndexEntry range = writer.append(new DictionaryEntry(page.title(), definitions));
                ranges.add(new TitledRange(page.title(), range));
            }
        }

        // the index follows the order of the titles, not the order of the file
        var order = new TitleOrder();
        ranges.sort((a, b) -> order.compare(a.title(), b.title()));

        var sorted = new ArrayList<IndexEntry>();
        for (TitledRange titled : ranges) {
            sorted.add(titled.range());
        }
        new IndexWriter().write(indexFile, sorted);

        return sorted.size();
    }

    private DefinitionsHeader header() {
        return new DefinitionsHeader("definition file", CREATION_DATE.format(Instant.now()),
                language.getCode(), codec.compression());
    }

    // cat frwiktionary.xml.bz2 | java fr.univ_eiffel.DictionaryMaker fr definitions
    // cat frwiktionary.xml.bz2 | java fr.univ_eiffel.DictionaryMaker fr compressed:definitions| java fr.univ_eiffel.DictionaryMaker fr definitions
    public static void main(String[] args) {
        if (args.length != 2) {
            System.err.println("usage: DictionaryMaker <language> <output name>  (bzip2 dump on stdin)");
            System.exit(1);
        }

        Language language;
        try {
            language = Language.fromCode(args[0]);
        }
        catch (IllegalArgumentException e) {
            System.err.println(e.getMessage());
            System.exit(1);
            return;
        }

        DictionaryName name = DictionaryName.parse(args[1]);
        Path definitionsFile = name.definitionsFile();
        Path indexFile = name.indexFile();

        EntryCodec codec = name.compressed() ? new CompressedEntryCodec(new JsonEntryCodec()) : new JsonEntryCodec();

        try (InputStream in = new BZip2CompressorInputStream(new BufferedInputStream(System.in), true)) {
            int count = new DictionaryMaker(language, codec).build(in, definitionsFile, indexFile);
            System.err.println(count + " words written to " + definitionsFile + " and " + indexFile);
        }
        catch (IOException | XMLStreamException e) {
            System.err.println("error: " + e.getMessage());
            System.exit(1);
        }
    }
}
