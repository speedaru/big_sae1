package fr.univ_eiffel.jdict;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.fasterxml.jackson.dataformat.yaml.YAMLFactory;
import org.junit.jupiter.api.Test;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;

class EntryFormatterTest {
    private final EntryFormatter formatter = new EntryFormatter();

    private static DictionaryEntry entry() {
        Map<String, List<String>> definitions = new LinkedHashMap<>();
        definitions.put("nom", List.of("[[étendue|Étendue]] de [[sable]]: « beau »", "{{lexique|math|fr}} Un \"truc\"", "# not a comment"));
        definitions.put("verbe", List.of("''Troisième personne'' de [[plager]]."));
        return new DictionaryEntry("plage", definitions);
    }

    @Test
    void jsonIsTheLineOfTheDefinitionsFile() throws IOException {
        String line = new String(new JsonEntryCodec().encode(entry()), StandardCharsets.UTF_8);

        assertEquals(line.stripTrailing(), formatter.format(entry(), OutputFormat.JSON));
    }

    @Test
    void yamlReadsBackToTheSameEntry() throws IOException {
        String yaml = formatter.format(entry(), OutputFormat.YAML);

        assertEquals(entry(), new ObjectMapper(new YAMLFactory()).readValue(yaml, DictionaryEntry.class));
    }

    @Test
    void yamlKeepsTheOrderOfTheTypesAndEndsWithoutNewline() throws IOException {
        String yaml = formatter.format(entry(), OutputFormat.YAML);

        assertEquals(true, yaml.indexOf("nom:") < yaml.indexOf("verbe:"));
        assertFalse(yaml.endsWith("\n"));
    }
}
