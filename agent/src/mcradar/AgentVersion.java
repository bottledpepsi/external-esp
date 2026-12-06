package mcradar;

import java.io.BufferedReader;
import java.io.InputStream;
import java.io.InputStreamReader;

/** The release version: the build scripts copy the repository's VERSION file into the jar as mcradar/VERSION. "unknown" without it. */
final class AgentVersion {
    static final String VALUE = read(AgentVersion.class.getResourceAsStream("/mcradar/VERSION"));

    static String read(InputStream in) {
        if (in == null) return "unknown";
        try {
            try {
                String line = new BufferedReader(new InputStreamReader(in, "UTF-8")).readLine();
                if (line == null) return "unknown";
                line = line.trim();
                return line.matches("[0-9A-Za-z.+-]{1,32}") ? line : "unknown";
            } finally { in.close(); }
        } catch (Exception e) { return "unknown"; }
    }

    private AgentVersion() { }
}
