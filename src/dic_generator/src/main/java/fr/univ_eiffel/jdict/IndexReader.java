package fr.univ_eiffel.jdict;

import java.io.Closeable;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;

public final class IndexReader implements Closeable {
    private static final int ENTRY_SIZE = 8;

    private final RandomAccessFile file;
    private final int headerSize = IndexWriter.HEADER.length();
    private final int count;

    public IndexReader(Path path) throws IOException {
        file = new RandomAccessFile(path.toFile(), "r");

        try {
            byte[] header = new byte[headerSize];
            if (file.length() < headerSize) {
                throw new IOException("not an index file: " + path);
            }
            file.readFully(header);
            if (!new String(header, StandardCharsets.US_ASCII).equals(IndexWriter.HEADER)) {
                throw new IOException("not an index file: " + path);
            }

            long body = file.length() - headerSize;
            if (body % ENTRY_SIZE != 0) {
                throw new IOException("truncated index file: " + path);
            }
            count = (int) (body / ENTRY_SIZE);
        }
        catch (IOException e) {
            file.close();
            throw e;
        }
    }

    public int count() {
        return count;
    }

    public IndexEntry get(int position) throws IOException {
        if (position < 0 || position >= count) {
            throw new IndexOutOfBoundsException("index entry " + position + " of " + count);
        }

        file.seek(headerSize + (long) position * ENTRY_SIZE);
        int start = file.readInt();
        int end = file.readInt();
        return new IndexEntry(start, end);
    }

    @Override
    public void close() throws IOException {
        file.close();
    }
}
