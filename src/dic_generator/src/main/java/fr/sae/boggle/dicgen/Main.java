package fr.sae.boggle.dicgen;

/**
 * Entry point of the L1 bis dictionary generator.
 * <p>
 * Usage (planned): {@code java -jar dic_generator.jar [options] corpus1.txt [corpus2.txt ...] -o dico.txt}
 * <p>
 * Pipeline: {@link CorpusReader} -> {@link WordExtractor} -> {@link WordNormalizer} -> {@link WordCounter}
 * -> {@link DictionaryFilter} -> {@link WeightPolicy} -> {@link DictionaryWriter}.
 */
public final class Main {

    private Main() {
    }

    public static void main(String[] args) {
        // TODO: parse args with CliOptions, run the pipeline, print errors on stderr, exit code != 0 on failure
        throw new UnsupportedOperationException("TODO");
    }
}
