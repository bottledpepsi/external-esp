package mcradar;

/** The version a launcher reports is its profile id; GameInfo reduces it to the Minecraft version (the ids below are from real dumps). */
public final class GameInfoTest {
    private static int fails = 0, checks = 0;
    private static void eq(String want, String got) { checks++; if (want == null ? got != null : !want.equals(got)) { fails++; System.out.println("FAIL: want " + want + ", got " + got); } }

    public static void main(String[] a) {
        eq("1.7.10", GameInfo.normalize("1.7.10-Forge10.13.4.1614-1.7.10"));
        eq("1.8.9", GameInfo.normalize("1.8.9-forge1.8.9-11.15.1.2318-1.8.9"));
        eq("1.12.2", GameInfo.normalize("1.12.2-forge-14.23.5.2860"));
        eq("1.16.5", GameInfo.normalize("1.16.5"));
        eq("1.20.6", GameInfo.normalize("1.20.6-fabric-0.16.14"));
        eq("1.21.11", GameInfo.normalize("1.21.11"));
        eq("26.1.2", GameInfo.normalize("26.1.2"));
        eq("26.2", GameInfo.normalize("26.2"));
        eq("26.4-rc-1", GameInfo.normalize("26.4-rc-1"));
        eq("1.21-pre-1", GameInfo.normalize("1.21-pre-1"));
        eq("fabric-loader-0.16.14-1.21.1", GameInfo.normalize("fabric-loader-0.16.14-1.21.1"));   // not a leading version: kept as reported
        eq("25w14a", GameInfo.normalize("25w14a"));
        eq(null, GameInfo.normalize(null));
        eq("1.8.9", GameInfo.fromCommandLine("net.minecraft.launchwrapper.Launch --version 1.8.9 --accessToken x"));
        eq(null, GameInfo.fromForge(GameInfoTest.class.getClassLoader()));                       // not Forge: no constant, no exception
        System.out.println(fails == 0 ? "ALL OK (" + checks + " checks)" : fails + " FAILURES (" + checks + " checks)");
        if (fails != 0) System.exit(1);
    }
}
