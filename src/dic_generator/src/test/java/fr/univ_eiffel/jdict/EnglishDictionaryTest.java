package fr.univ_eiffel.jdict;

import fr.univ_eiffel.DictionaryMaker;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import javax.xml.stream.XMLStreamException;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;

import static org.junit.jupiter.api.Assertions.assertEquals;

class EnglishDictionaryTest {
    private static final String XML = """
            <mediawiki>
            <page><title>cat</title><ns>0</ns><revision><text>==English==
            ===Noun===
            # A [[feline]].
            ==French==
            ===Noun===
            # Un mot.
            </text></revision></page>
            <page><title>NASA</title><ns>0</ns><revision><text>==English==
            ===Proper noun===
            # {{acronym of|en|National Aeronautics and Space Administration}}.
            </text></revision></page>
            <page><title>cab</title><ns>0</ns><revision><text>==English==
            ===Noun===
            # {{abbreviation of|en|cabriolet}}.
            </text></revision></page>
            <page><title>chat</title><ns>0</ns><revision><text>==French==
            ===Nom commun===
            # Un animal.
            </text></revision></page>
            <page><title>colour</title><ns>0</ns><revision><text>==English==
            ===Noun===
            # {{standard spelling of|en|color}}.
            </text></revision></page>
            </mediawiki>
            """;

    @TempDir
    Path dir;

    private void build() throws IOException, XMLStreamException {
        new DictionaryMaker("en", Languages.ENGLISH.parser(), new JsonEntryCodec()).build(
                new ByteArrayInputStream(XML.getBytes(StandardCharsets.UTF_8)),
                dir.resolve("definitions.dict"), dir.resolve("definitions.index"));
    }

    private String run(boolean extractor, String... args) {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        PrintStream stream = new PrintStream(out, true, StandardCharsets.UTF_8);
        int code = extractor ? NormalizedExtractor.run(args, stream, System.err) : DictionarySearcher.run(args, stream, System.err);
        assertEquals(0, code);
        return out.toString(StandardCharsets.UTF_8);
    }

    @Test
    void keepsOnlyTheWordsWithAnEnglishSection() throws IOException, XMLStreamException {
        build();

        try (DictionaryReader reader = DictionaryReader.open(dir.resolve("definitions.dict"), dir.resolve("definitions.index"))) {
            assertEquals(4, reader.count());
        }
    }

    @Test
    void headerNamesTheLanguage() throws IOException, XMLStreamException {
        build();

        assertEquals("en", DefinitionsHeader.read(dir.resolve("definitions.dict")).get("language"));
    }

    @Test
    void searcherFindsTheEnglishDefinitions() throws IOException, XMLStreamException {
        build();

        String output = run(false, dir.resolve("definitions").toString(), "cat");
        assertEquals("{\"title\":\"cat\",\"definitions\":{\"noun\":[\"A [[feline]].\"]}}", output.strip());
    }

    @Test
    void extractorDropsTheAbbreviationsOfTheEnglishTemplates() throws IOException, XMLStreamException {
        build();

        assertEquals("CAT\nCOLOUR\n", run(true, dir.resolve("definitions").toString()));
    }
}
