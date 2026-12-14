package fr.univ_eiffel.jdict;

import module java.base;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonInclude;
import com.fasterxml.jackson.annotation.JsonProperty;
import com.fasterxml.jackson.annotation.JsonPropertyOrder;
import com.fasterxml.jackson.databind.ObjectMapper;

// the first line of a definitions file
@JsonPropertyOrder({"description", "created_on", "language", "compression"})
@JsonIgnoreProperties(ignoreUnknown = true)
public record DefinitionsHeader(
        String description,
        @JsonProperty("created_on") String createdOn,
        String language,
        @JsonInclude(JsonInclude.Include.NON_NULL) String compression
) {
    public static DefinitionsHeader read(Path definitionsFile) throws IOException {
        try (var file = new RandomAccessFile(definitionsFile.toFile(), "r")) {
            // readLine only handles ASCII, which is enough for the header
            String line = file.readLine();
            if (line == null) {
                throw new IOException("empty definitions file: " + definitionsFile);
            }
            return new ObjectMapper().readValue(line, DefinitionsHeader.class);
        }
    }
}
