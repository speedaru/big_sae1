package fr.univ_eiffel;

import fr.univ_eiffel.jdict.CompressedEntryCodec;
import fr.univ_eiffel.jdict.DefinitionParser;
import fr.univ_eiffel.jdict.DefinitionsWriter;
import fr.univ_eiffel.jdict.DictionaryEntry;
import fr.univ_eiffel.jdict.DictionaryName;
import fr.univ_eiffel.jdict.DumpReader;
import fr.univ_eiffel.jdict.EntryCodec;
import fr.univ_eiffel.jdict.IndexEntry;
import fr.univ_eiffel.jdict.IndexWriter;
import fr.univ_eiffel.jdict.JsonEntryCodec;
import fr.univ_eiffel.jdict.Language;
import fr.univ_eiffel.jdict.Languages;
import fr.univ_eiffel.jdict.TitleOrder;
import org.apache.commons.compress.compressors.bzip2.BZip2CompressorInputStream;

import javax.xml.stream.XMLStreamException;
import java.io.BufferedInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.UncheckedIOException;
import java.nio.file.Path;
import java.time.Instant;
import java.time.ZoneOffset;
import java.time.format.DateTimeFormatter;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

public final class DictionaryMaker {
    private static final DateTimeFormatter CREATION_DATE = DateTimeFormatter.ofPattern("yyyyMMdd'T'HHmmss'Z'").withZone(ZoneOffset.UTC);

    private record TitledRange(String title, IndexEntry range) { }

    private final String language;
    private final DefinitionParser parser;
    private final EntryCodec codec;

    public DictionaryMaker(String language, DefinitionParser parser, EntryCodec codec) {
        this.language = language;
        this.parser = parser;
        this.codec = codec;
    }

    // returns how many words were written
    public int build(InputStream xml, Path definitionsFile, Path indexFile) throws IOException, XMLStreamException {
        List<TitledRange> ranges = new ArrayList<>();

        try (DefinitionsWriter writer = new DefinitionsWriter(definitionsFile, header(), codec)) {
            try {
                new DumpReader().readPages(xml, page -> {
                    Map<String, List<String>> definitions = parser.parse(page.text());
                    if (definitions.isEmpty()) {
                        return;
                    }

                    try {
                        IndexEntry range = writer.append(new DictionaryEntry(page.title(), definitions));
                        ranges.add(new TitledRange(page.title(), range));
                    }
                    catch (IOException e) {
                        throw new UncheckedIOException(e);
                    }
                });
            }
            catch (UncheckedIOException e) {
                throw e.getCause();
            }
        }

        ranges.sort(Comparator.comparing(TitledRange::title, new TitleOrder()));

        List<IndexEntry> sorted = new ArrayList<>();
        for (TitledRange titled : ranges) {
            sorted.add(titled.range());
        }
        new IndexWriter().write(indexFile, sorted);

        return sorted.size();
    }

    private Map<String, String> header() {
        Map<String, String> header = new LinkedHashMap<>();
        header.put("description", "definition file");
        header.put("created_on", CREATION_DATE.format(Instant.now()));
        header.put("language", language);
        if (codec.compression() != null) {
            header.put("compression", codec.compression());
        }
        return header;
    }

    // cat frwiktionary.xml.bz2 | java fr.univ_eiffel.DictionaryMaker fr definitions
    // cat frwiktionary.xml.bz2 | java fr.univ_eiffel.DictionaryMaker fr compressed:definitions| java fr.univ_eiffel.DictionaryMaker fr definitions
    public static void main(String[] args) {
        if (args.length != 2) {
            System.err.println("usage: DictionaryMaker <language> <output name>  (bzip2 dump on stdin)");
            System.exit(1);
        }

        String language = args[0];
        Language support = Languages.find(language).orElse(null);
        if (support == null) {
            System.err.println("unsupported language: " + language);
            System.exit(1);
        }

        DictionaryName name = DictionaryName.parse(args[1]);
        Path definitionsFile = name.definitionsFile();
        Path indexFile = name.indexFile();

        EntryCodec codec = name.compressed() ? new CompressedEntryCodec(new JsonEntryCodec()) : new JsonEntryCodec();

        try (InputStream in = new BZip2CompressorInputStream(new BufferedInputStream(System.in), true)) {
            int count = new DictionaryMaker(language, support.parser(), codec).build(in, definitionsFile, indexFile);
            System.err.println(count + " words written to " + definitionsFile + " and " + indexFile);
        }
        catch (IOException | XMLStreamException e) {
            System.err.println("error: " + e.getMessage());
            System.exit(1);
        }
    }
}
