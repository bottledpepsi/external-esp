package fake.game;

/** Stand-ins for the objects of the two FOV shapes (see FovRootTest). Outside package mcradar on purpose: the agent never walks its own classes. */
public final class FovFakes {
    private FovFakes() { }

    public static final class Cam { public double x, y, z; public float yRot, xRot; }
    public static final class Dispatcher { public static Dispatcher INSTANCE; public Cam camera = new Cam(); }
    public static final class NewRenderer { double getFov(Cam c, float partial, boolean useSetting) { return 71.5; } }
    public static final class OldRenderer { float getFovModifier(float partial, boolean useSetting) { return 68f; } }
    public static final class Unrelated { public int a; float scale(float f, boolean b) { return 1.0f; } }   // right shape, implausible FOV: must not be taken
    public static final class Dud { public int n; }
    public static final class Game { public static Game INSTANCE; public Unrelated other = new Unrelated(); public NewRenderer newRenderer; public OldRenderer oldRenderer; public Dud dud; }

}
