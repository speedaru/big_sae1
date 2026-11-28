package fr.univ_eiffel.jdict;

import javax.xml.stream.XMLInputFactory;
import javax.xml.stream.XMLStreamConstants;
import javax.xml.stream.XMLStreamException;
import javax.xml.stream.XMLStreamReader;
import java.io.InputStream;
import java.util.function.Consumer;

public final class DumpReader {
    private static final int WORD_NAMESPACE = 0;

    // reads the xml page by page
    public void readPages(InputStream xml, Consumer<WikiPage> pageConsumer) throws XMLStreamException {
        XMLInputFactory factory = XMLInputFactory.newFactory();
        factory.setProperty(XMLInputFactory.SUPPORT_DTD, false);
        factory.setProperty(XMLInputFactory.IS_SUPPORTING_EXTERNAL_ENTITIES, false);
        // no DTD means no custom entities, the default limits would only reject the very long pages
        factory.setProperty("jdk.xml.maxGeneralEntitySizeLimit", 0);
        factory.setProperty("jdk.xml.totalEntitySizeLimit", 0);
        factory.setProperty("jdk.xml.entityExpansionLimit", 0);

        XMLStreamReader reader = factory.createXMLStreamReader(xml);
        try {
            boolean inPage = false;
            String title = "";
            String text = "";
            int namespace = -1;

            while (reader.hasNext()) {
                int event = reader.next();

                if (event == XMLStreamConstants.START_ELEMENT) {
                    String name = reader.getLocalName();
                    if (name.equals("page")) {
                        inPage = true;
                        title = "";
                        text = "";
                        namespace = -1;
                    }
                    else if (inPage && name.equals("title")) {
                        title = reader.getElementText();
                    }
                    else if (inPage && name.equals("ns")) {
                        namespace = Integer.parseInt(reader.getElementText().trim());
                    }
                    else if (inPage && name.equals("text")) {
                        text = reader.getElementText();
                    }
                }
                else if (event == XMLStreamConstants.END_ELEMENT && reader.getLocalName().equals("page")) {
                    if (namespace == WORD_NAMESPACE) {
                        pageConsumer.accept(new WikiPage(title, text));
                    }
                    inPage = false;
                }
            }
        }
        finally {
            reader.close();
        }
    }
}
