package fake.game;

/**
 * Entity classes in the two naming styles that EntityKinds could not read before: Forge 1.7.10 - 1.12.2 ("EntityZombie") and an obfuscated client
 * ("class_1642" with a class_1299 type that prints "entity.minecraft.zombie"). Outside package mcradar: the agent never walks its own classes.
 */
public final class TypeFakes {
    private TypeFakes() { }

    // ---- legacy names (MCP, 1.7.10 - 1.12.2) ----
    public static class EntityLivingBase { }
    public static class EntityLiving extends EntityLivingBase { }
    public static class EntityCreature extends EntityLiving { }
    public static class EntityMob extends EntityCreature { }
    public static class EntityAnimal extends EntityCreature { }
    public static class EntityAmbientCreature extends EntityLiving { }
    public static class EntityZombie extends EntityMob { }
    public static class EntityPigZombie extends EntityZombie { }
    public static class EntityCreeper extends EntityMob { }
    public static class EntityEnderman extends EntityMob { }
    public static class EntityCaveSpider extends EntityMob { }
    public static class EntitySlime extends EntityLiving { }
    public static class EntityMagmaCube extends EntitySlime { }
    public static class EntityPig extends EntityAnimal { }
    public static class EntityWolf extends EntityAnimal { }
    public static class EntityBat extends EntityAmbientCreature { }
    public static class EntitySnowman extends EntityLiving { }
    public static class EntityDragon extends EntityLiving { }
    public static class Entity { }
    public static class EntityItem extends Entity { }
    public static class EntityPlayer extends EntityLivingBase { }
    public static class EntityPlayerSP extends EntityPlayer { }
    public static class EntityArmorStand extends EntityLivingBase { }
    public static class EntityBoat extends Entity { }
    public static class EntityMinecart extends Entity { }
    public static class EntityMinecartChest extends EntityMinecart { }
    public static class EntityXPOrb extends Entity { }
    public static class EntityThrowable extends Entity { }
    public static class EntitySnowball extends EntityThrowable { }
    public static class EntityArrow extends Entity { }
    public static class EntityTippedArrow extends EntityArrow { }
    public static class EntitySmallFireball extends Entity { }
    public static class EntityFallingBlock extends Entity { }

    // ---- obfuscated names, with an entity type that prints its registry key ----
    public enum class_1311 { MONSTER, CREATURE, AMBIENT, AXOLOTLS, WATER_CREATURE, MISC }
    public static final class class_1299 {
        final String key; final class_1311 group; int unrelated = 3;
        public class_1299(String key, class_1311 group) { this.key = key; this.group = group; }
        @Override public String toString() { return "entity." + key; }
    }
    public static class class_1297 {
        public final class_1299 field_5961;          // Entity.type
        public Object notAType = new Object();        // never asked: its class has no toString of its own
        public class_1297(String key, class_1311 group) { field_5961 = new class_1299(key, group); }
    }
    public static final class class_1642 extends class_1297 { public class_1642(String k, class_1311 g) { super(k, g); } }   // one class, several types: the id is per entity
}
