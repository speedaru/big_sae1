package fr.univ_eiffel.jdict;

import com.fasterxml.jackson.databind.ObjectMapper;

import java.io.IOException;
import java.util.Arrays;

// one JSON object per line
public final class JsonEntryCodec implements EntryCodec {
    private final ObjectMapper mapper = new ObjectMapper();

    @Override
    public byte[] encode(DictionaryEntry entry) throws IOException {
        byte[] json = mapper.writeValueAsBytes(entry);
        byte[] line = Arrays.copyOf(json, json.length + 1);
        line[json.length] = '\n';
        return line;
    }

    @Override
    public DictionaryEntry decode(byte[] data) throws IOException {
        return mapper.readValue(data, DictionaryEntry.class);
    }
}
