package fr.univ_eiffel.jdict;

import java.io.Closeable;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.file.Path;

public final class DictionaryReader implements Closeable {
    private final IndexReader index;
    private final RandomAccessFile definitions;
    private final EntryCodec codec;

    public DictionaryReader(Path definitionsFile, Path indexFile, EntryCodec codec) throws IOException {
        this.codec = codec;
        this.index = new IndexReader(indexFile);

        try {
            this.definitions = new RandomAccessFile(definitionsFile.toFile(), "r");
        }
        catch (IOException e) {
            index.close();
            throw e;
        }
    }

    // the codec is chosen from the header of the definitions file
    public static DictionaryReader open(Path definitionsFile, Path indexFile) throws IOException {
        String compression = DefinitionsHeader.read(definitionsFile).get("compression");
        return new DictionaryReader(definitionsFile, indexFile, EntryCodecs.forCompression(compression));
    }

    public int count() {
        return index.count();
    }

    public DictionaryEntry get(int position) throws IOException {
        IndexEntry range = index.get(position);

        byte[] data = new byte[range.end() - range.start() + 1];
        definitions.seek(range.start());
        definitions.readFully(data);
        return codec.decode(data);
    }

    @Override
    public void close() throws IOException {
        try {
            definitions.close();
        }
        finally {
            index.close();
        }
    }
}
