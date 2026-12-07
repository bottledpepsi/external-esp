package mcradar;

import fake.game.FovFakes.*;
import java.lang.instrument.Instrumentation;
import java.lang.reflect.Field;
import java.lang.reflect.InvocationHandler;
import java.lang.reflect.Method;
import java.lang.reflect.Proxy;

/**
 * The FOV method lives on an object the camera's path does not lead to. Two shapes from the real dumps:
 *  - Forge 1.16.5: the camera hangs off the tile-entity dispatcher singleton, the game renderer (getFov(camera, float, boolean) -> double) sits under
 *    the Minecraft singleton;
 *  - Forge 1.7.10 - 1.12.2: there is no camera object at all, the game renderer has getFOVModifier(float, boolean) -> float.
 */
public final class FovRootTest {  // the stand-in game classes are in package fake.game: the agent skips its own package when it walks
    private static int fails = 0, checks = 0;
    private static void check(boolean ok, String what) { checks++; if (!ok) { fails++; System.out.println("FAIL: " + what); } }

    private static Instrumentation inst() {
        final Class<?>[] all = {Dispatcher.class, Game.class};
        return (Instrumentation) Proxy.newProxyInstance(FovRootTest.class.getClassLoader(), new Class<?>[] {Instrumentation.class}, new InvocationHandler() {
            public Object invoke(Object p, Method m, Object[] a) {
                if (m.getName().equals("getAllLoadedClasses")) return all;
                Class<?> r = m.getReturnType();
                return r == boolean.class ? Boolean.FALSE : r == long.class ? Long.valueOf(0) : null;
            }
        });
    }

    private static Object call(Object o, String name, Class<?>[] types, Object... args) throws Exception {
        Method m = o.getClass().getDeclaredMethod(name, types); m.setAccessible(true); return m.invoke(o, args);
    }

    public static void main(String[] a) throws Exception {
        // 1.16.5 shape: camera object known, FOV method under a different singleton
        Dispatcher.INSTANCE = new Dispatcher();
        Game.INSTANCE = new Game(); Game.INSTANCE.newRenderer = new NewRenderer();
        CameraScanner s = new CameraScanner(new Probe(inst(), AgentConfig.parse("port=47615")));
        boolean found = (Boolean) call(s, "searchFovFromRoots", new Class<?>[] {Object.class}, Dispatcher.INSTANCE.camera);
        check(found, "the FOV method is found under the other singleton");
        check(s.fovMethod != null && s.fovMethod.getName().equals("getFov") && s.fovTakesCam, "it is the (camera, float, boolean) form");
        check(s.holderPath != null && s.holderPath.follow() == Game.INSTANCE.newRenderer, "the holder path leads back to the renderer");
        check(s.fovStrategy.startsWith("singleton "), "the strategy says where it was found: " + s.fovStrategy);

        // 1.7.10 - 1.12.2 shape: no camera object, (float, boolean) -> float
        Game.INSTANCE = new Game(); Game.INSTANCE.oldRenderer = new OldRenderer();
        s = new CameraScanner(new Probe(inst(), AgentConfig.parse("port=47615")));
        Field ws = CameraScanner.class.getDeclaredField("windowStart"); ws.setAccessible(true); ws.setLong(s, 0);
        Snapshot.Cam c = s.readFovOnly(new double[] {1, 2, 3}, 90f, 10f);
        check(c != null, "a FOV-only camera is produced");
        if (c != null) {
            check(c.fov == 68f, "with the game's FOV: " + c.fov);
            check(c.x == 1 && c.y == 2 && c.z == 3 && c.yaw == 90f && c.pitch == 10f && c.mode == 1, "the pose is the player's, first person");
        }
        check(s.describe.contains("player pose + game FOV"), "the description says so: " + s.describe);

        // nothing plausible anywhere: no camera, no invented FOV
        Game.INSTANCE = new Game(); Game.INSTANCE.dud = new Dud();
        s = new CameraScanner(new Probe(inst(), AgentConfig.parse("port=47615")));
        ws.setLong(s, 0);
        check(s.readFovOnly(new double[] {0, 0, 0}, 0f, 0f) == null, "no FOV method -> no camera (the overlay reconstructs with the configured FOV)");

        System.out.println(fails == 0 ? "ALL OK (" + checks + " checks)" : fails + " FAILURES (" + checks + " checks)");
        if (fails != 0) System.exit(1);
    }
}
