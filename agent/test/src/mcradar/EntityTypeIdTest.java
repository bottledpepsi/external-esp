package mcradar;

import fake.game.TypeFakes.*;

/** Entity categories from old Forge names and from registry ids (obfuscated clients). */
public final class EntityTypeIdTest {
    private static int fails = 0, checks = 0;
    private static void kind(int want, Object o, String what) {
        checks++;
        int got = EntityKinds.classify(o.getClass());
        if (got != want) { fails++; System.out.println("FAIL: " + what + ": kind " + got + ", want " + want); }
    }
    private static void typed(int want, String key, class_1311 g, String what) {
        checks++;
        String[] t = EntityTypeId.read(new class_1642(key, g));
        int got = t == null ? -2 : EntityKinds.classifyTypeId(t[0], t[1]);
        if (got != want) { fails++; System.out.println("FAIL: " + what + ": kind " + got + ", want " + want + (t == null ? " (no type read)" : " id " + t[0] + " group " + t[1])); }
    }
    private static void eq(Object want, Object got, String what) { checks++; if (!want.equals(got)) { fails++; System.out.println("FAIL: " + what + ": " + got + ", want " + want); } }

    public static void main(String[] a) {
        final int H = Snapshot.KIND_HOSTILE, P = Snapshot.KIND_PASSIVE, N = Snapshot.KIND_NEUTRAL, J = Snapshot.KIND_PROJECTILE, X = Snapshot.KIND_XP;
        // 1.7.10 - 1.12.2 (MCP): the Entity prefix is not part of the meaning
        kind(H, new EntityZombie(), "EntityZombie"); kind(H, new EntityCreeper(), "EntityCreeper"); kind(N, new EntityPigZombie(), "EntityPigZombie (neutral, though a zombie)");
        kind(N, new EntityEnderman(), "EntityEnderman"); kind(N, new EntityCaveSpider(), "EntityCaveSpider"); kind(N, new EntityWolf(), "EntityWolf");
        kind(H, new EntitySlime(), "EntitySlime"); kind(H, new EntityMagmaCube(), "EntityMagmaCube");
        kind(P, new EntityPig(), "EntityPig"); kind(P, new EntityBat(), "EntityBat"); kind(P, new EntitySnowman(), "EntitySnowman");
        kind(H, new EntityDragon(), "EntityDragon");
        kind(-1, new EntityItem(), "EntityItem"); kind(-1, new EntityPlayerSP(), "EntityPlayerSP"); kind(-1, new EntityArmorStand(), "EntityArmorStand");
        kind(-1, new EntityBoat(), "EntityBoat"); kind(-1, new EntityMinecartChest(), "EntityMinecartChest"); kind(-1, new EntityFallingBlock(), "EntityFallingBlock");
        kind(X, new EntityXPOrb(), "EntityXPOrb");
        kind(J, new EntitySnowball(), "EntitySnowball"); kind(J, new EntityArrow(), "EntityArrow"); kind(J, new EntityTippedArrow(), "EntityTippedArrow"); kind(J, new EntitySmallFireball(), "EntitySmallFireball");
        // an old EntityMob is the hostile BASE, not the generic mob bucket
        eq("Monster", EntityKinds.chain(EntityMob.class)[0], "EntityMob reads as the hostile base");
        eq("Zombie", EntityKinds.label(EntityZombie.class).replace("Entity", ""), "label");

        // obfuscated names: by registry id
        typed(H, "minecraft.zombie", class_1311.MONSTER, "zombie");
        typed(P, "minecraft.sheep", class_1311.CREATURE, "sheep");
        typed(N, "minecraft.enderman", class_1311.MONSTER, "enderman (table beats the spawn group)");
        typed(N, "minecraft.spider", class_1311.MONSTER, "spider");
        typed(N, "minecraft.zombified_piglin", class_1311.MONSTER, "zombified piglin");
        typed(H, "minecraft.wither_skeleton", class_1311.MONSTER, "wither skeleton (snake case)");
        typed(P, "minecraft.glow_squid", class_1311.CREATURE, "glow squid");
        typed(P, "minecraft.some_new_animal", class_1311.CREATURE, "a mob a later version adds: placed by its spawn group");
        typed(H, "minecraft.some_new_monster", class_1311.MONSTER, "a monster a later version adds");
        typed(H, "mymod.boss", class_1311.MONSTER, "a mod's monster keeps its namespace and is placed by the group");
        typed(-1, "minecraft.item", class_1311.MISC, "item");
        typed(-1, "minecraft.oak_boat", class_1311.MISC, "boat");
        typed(-1, "minecraft.chest_minecart", class_1311.MISC, "minecart");
        typed(-1, "minecraft.armor_stand", class_1311.MISC, "armor stand");
        typed(-1, "minecraft.player", class_1311.MISC, "player");
        typed(X, "minecraft.experience_orb", class_1311.MISC, "experience orb");
        typed(J, "minecraft.arrow", class_1311.MISC, "arrow");
        typed(J, "minecraft.ender_pearl", class_1311.MISC, "ender pearl");
        typed(J, "minecraft.small_fireball", class_1311.MISC, "small fireball");
        typed(-1, "minecraft.some_new_thing", class_1311.MISC, "an unknown MISC id is not reported");
        eq("WitherSkeleton", EntityKinds.labelOfId("wither_skeleton"), "label of an id");
        eq("Boss", EntityKinds.labelOfId("mymod:boss"), "label of a namespaced id");
        // the same class, different types: the id is read per entity
        EntityTypeId.reset();
        class_1642 z = new class_1642("minecraft.zombie", class_1311.MONSTER), s = new class_1642("minecraft.sheep", class_1311.CREATURE);
        eq("zombie", EntityTypeId.read(z)[0], "first entity of the class"); eq("sheep", EntityTypeId.read(s)[0], "second entity of the same class");
        eq("MONSTER", EntityTypeId.read(z)[1], "spawn group"); eq("CREATURE", EntityTypeId.read(s)[1], "spawn group 2");
        checks++; if (EntityTypeId.read(new EntityZombie()) != null) { fails++; System.out.println("FAIL: a class without a type field reads one"); }
        checks++; if (EntityTypeId.read(null) != null) { fails++; System.out.println("FAIL: null"); }
        System.out.println(fails == 0 ? "ALL OK (" + checks + " checks)" : fails + " FAILURES (" + checks + " checks)");
        if (fails != 0) System.exit(1);
    }
}
