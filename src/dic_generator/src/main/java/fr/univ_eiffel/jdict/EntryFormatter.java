package fr.univ_eiffel.jdict;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.fasterxml.jackson.dataformat.yaml.YAMLFactory;
import com.fasterxml.jackson.dataformat.yaml.YAMLGenerator;

import java.io.IOException;

public final class EntryFormatter {
    private final ObjectMapper json = new ObjectMapper();
    private final ObjectMapper yaml = new ObjectMapper(
            new YAMLFactory().enable(YAMLGenerator.Feature.MINIMIZE_QUOTES));

    public String format(DictionaryEntry entry, OutputFormat format) throws IOException {
        return switch (format) {
            case JSON -> json.writeValueAsString(entry);
            case YAML -> yaml.writeValueAsString(entry).stripTrailing();
        };
    }
}
