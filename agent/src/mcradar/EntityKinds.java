package mcradar;

import java.util.Arrays;
import java.util.HashSet;
import java.util.Set;

/**
 * Which wire-v6 category (Snapshot.KIND_*) an entity belongs to, decided from its class: the simple name of the class and of every superclass up to
 * Object. Pure: no game access, unit tested with plain Java classes (EntityKindsTest).
 *
 * This only works when the game's class names are readable (Mojang or Yarn mappings; a client without obfuscation). With vanilla obfuscated names
 * ("bgb", "a") nothing matches, classify() returns -1 for everything and no E lines are written - the feature is simply absent, never wrong. Names that
 * mean nothing to the tables below are not guessed at: a class that is a living thing by its bases (LivingEntity / Mob) but is not listed is KIND_OTHER.
 *
 * Order of decision: not interesting (players, items, vehicles, markers ...) -> -1; experience orb -> XP; an exact class name in the neutral / hostile /
 * passive / projectile tables; then the base classes (Projectile ..., Monster ..., Animal ...); then Mob / LivingEntity -> OTHER.
 */
final class EntityKinds {
    private EntityKinds() { }

    private static Set<String> set(String... s) { return new HashSet<String>(Arrays.asList(s)); }

    /** Never drawn here: players and items have their own records; the rest is scenery, vehicles or invisible helpers. */
    private static final Set<String> EXCLUDED = set(
            "Player", "AbstractClientPlayer", "LocalPlayer", "RemotePlayer", "ServerPlayer", "ClientPlayerEntity", "OtherClientPlayerEntity", "PlayerEntity",
            "AbstractClientPlayerEntity", "ServerPlayerEntity",
            "ItemEntity", "ItemFrame", "GlowItemFrame", "ItemFrameEntity", "GlowItemFrameEntity", "HangingEntity", "AbstractDecorationEntity", "Painting", "PaintingEntity",
            "ArmorStand", "ArmorStandEntity", "Boat", "ChestBoat", "BoatEntity", "AbstractBoat", "Minecart", "AbstractMinecart", "AbstractMinecartContainer", "MinecartEntity",
            "AbstractMinecartEntity", "FallingBlockEntity", "PrimedTnt", "TntEntity", "LightningBolt", "LightningEntity", "AreaEffectCloud", "AreaEffectCloudEntity",
            "Marker", "MarkerEntity", "Interaction", "InteractionEntity", "DisplayEntity", "Display", "BlockDisplay", "ItemDisplay", "TextDisplay", "EndCrystal",
            "EndCrystalEntity", "LeashFenceKnotEntity", "LeashFenceKnot", "EvokerFangs", "EvokerFangsEntity");

    private static final Set<String> XP = set("ExperienceOrb", "ExperienceOrbEntity", "XpOrb", "EntityXPOrb");

    private static final Set<String> NEUTRAL = set(
            "Enderman", "EndermanEntity", "ZombifiedPiglin", "ZombifiedPiglinEntity", "PigZombie", "Wolf", "WolfEntity", "IronGolem", "IronGolemEntity", "Bee", "BeeEntity",
            "Llama", "LlamaEntity", "TraderLlama", "TraderLlamaEntity", "PolarBear", "PolarBearEntity", "Dolphin", "DolphinEntity", "Panda", "PandaEntity",
            "Goat", "GoatEntity", "SpiderJockey", "Spider", "SpiderEntity", "CaveSpider", "CaveSpiderEntity");

    private static final Set<String> HOSTILE = set(
            "Zombie", "ZombieEntity", "Husk", "HuskEntity", "Drowned", "DrownedEntity", "ZombieVillager", "ZombieVillagerEntity", "Skeleton", "SkeletonEntity", "Stray", "StrayEntity",
            "WitherSkeleton", "WitherSkeletonEntity", "Bogged", "BoggedEntity", "Creeper", "CreeperEntity", "Witch", "WitchEntity", "Slime", "SlimeEntity", "MagmaCube", "MagmaCubeEntity",
            "Ghast", "GhastEntity", "Blaze", "BlazeEntity", "Phantom", "PhantomEntity", "Pillager", "PillagerEntity", "Vindicator", "VindicatorEntity", "Evoker", "EvokerEntity",
            "Ravager", "RavagerEntity", "Vex", "VexEntity", "Guardian", "GuardianEntity", "ElderGuardian", "ElderGuardianEntity", "Shulker", "ShulkerEntity", "Silverfish", "SilverfishEntity",
            "Endermite", "EndermiteEntity", "Hoglin", "HoglinEntity", "Zoglin", "ZoglinEntity", "PiglinBrute", "PiglinBruteEntity", "Wither", "WitherEntity", "EnderDragon", "EnderDragonEntity",
            "Warden", "WardenEntity", "Breeze", "BreezeEntity", "Creaking", "CreakingEntity", "Giant", "GiantEntity", "Illusioner", "IllusionerEntity");

    private static final Set<String> PASSIVE = set(
            "Cow", "CowEntity", "Mooshroom", "MooshroomEntity", "MushroomCow", "Pig", "PigEntity", "Sheep", "SheepEntity", "Chicken", "ChickenEntity", "Horse", "HorseEntity",
            "Donkey", "DonkeyEntity", "Mule", "MuleEntity", "SkeletonHorse", "SkeletonHorseEntity", "ZombieHorse", "ZombieHorseEntity", "Cat", "CatEntity", "Ocelot", "OcelotEntity",
            "Rabbit", "RabbitEntity", "Fox", "FoxEntity", "Turtle", "TurtleEntity", "Cod", "CodEntity", "Salmon", "SalmonEntity", "Squid", "SquidEntity", "GlowSquid", "GlowSquidEntity",
            "Bat", "BatEntity", "Parrot", "ParrotEntity", "Villager", "VillagerEntity", "WanderingTrader", "WanderingTraderEntity", "Allay", "AllayEntity", "Axolotl", "AxolotlEntity",
            "Frog", "FrogEntity", "Tadpole", "TadpoleEntity", "Camel", "CamelEntity", "Sniffer", "SnifferEntity", "Strider", "StriderEntity", "TropicalFish", "TropicalFishEntity",
            "Pufferfish", "PufferfishEntity", "PufferFish", "Armadillo", "ArmadilloEntity", "SnowGolem", "SnowGolemEntity", "Piglin", "PiglinEntity", "Happy_Ghast", "HappyGhast");

    private static final Set<String> PROJECTILE_NAMES = set(
            "Arrow", "ArrowEntity", "SpectralArrow", "SpectralArrowEntity", "ThrownTrident", "TridentEntity", "Snowball", "SnowballEntity", "ThrownEnderpearl", "EnderPearlEntity",
            "ThrownEgg", "EggEntity", "Fireball", "SmallFireball", "LargeFireball", "FireballEntity", "SmallFireballEntity", "WitherSkull", "WitherSkullEntity", "ShulkerBullet",
            "ShulkerBulletEntity", "FishingHook", "FishingBobberEntity", "ThrownPotion", "PotionEntity", "ThrownExperienceBottle", "ExperienceBottleEntity", "FireworkRocketEntity",
            "DragonFireball", "DragonFireballEntity", "WindCharge", "WindChargeEntity", "BreezeWindCharge", "LlamaSpit", "LlamaSpitEntity", "EyeOfEnder", "EyeOfEnderEntity", "ThrownEnderEye");

    private static final Set<String> PROJECTILE_BASES = set(
            "Projectile", "ProjectileEntity", "AbstractArrow", "PersistentProjectileEntity", "ThrowableProjectile", "ThrownItemEntity", "AbstractHurtingProjectile",
            "ExplosiveProjectileEntity", "ThrowableItemProjectile", "AbstractWindCharge", "ThrowableEntity", "AbstractArrowEntity", "DamagingProjectileEntity", "AbstractFireballEntity");

    private static final Set<String> HOSTILE_BASES = set("Monster", "HostileEntity", "Enemy", "PatrollingMonster", "PatrolEntity", "AbstractIllager", "RaiderEntity", "Raider",
            "AbstractSkeleton", "AbstractSkeletonEntity", "MonsterEntity", "AbstractRaiderEntity", "SpellcastingIllagerEntity", "AbstractIllagerEntity", "SpellcasterIllager", "SpellcastingIllagerEntity", "ZombieEntity", "GuardianEntity", "Guardian");

    private static final Set<String> PASSIVE_BASES = set("Animal", "AnimalEntity", "PassiveEntity", "AgeableMob", "WaterAnimal", "WaterCreatureEntity", "AmbientCreature", "AbstractFish",
            "FishEntity", "SchoolingFishEntity", "AbstractSchoolingFish", "TameableAnimal", "TameableEntity", "AbstractHorse", "AbstractHorseEntity", "AbstractVillager", "MerchantEntity",
            "AbstractChestedHorse", "AbstractDonkeyEntity", "TameableEntity", "AbstractChestedHorseEntity", "WaterMobEntity", "AgeableEntity");

    private static final Set<String> LIVING_BASES = set("Mob", "MobEntity", "LivingEntity", "PathfinderMob", "PathAwareEntity", "FlyingMob", "FlyingEntity", "Creature", "CreatureEntity", "LivingBase");

    /** Base classes of 1.7.10 - 1.12.2 (MCP names) whose meaning is not their name without the "Entity" prefix. */
    private static final java.util.Map<String, String> LEGACY_BASES = new java.util.HashMap<String, String>();
    static {
        String[][] m = {{"EntityMob", "Monster"}, {"EntityAnimal", "Animal"}, {"EntityAgeable", "AgeableMob"}, {"EntityTameable", "TameableAnimal"}, {"EntityWaterMob", "WaterAnimal"},
            {"EntityAmbientCreature", "AmbientCreature"}, {"EntityFlying", "FlyingMob"}, {"EntityLivingBase", "LivingEntity"}, {"EntityLiving", "Mob"}, {"EntityCreature", "Creature"},
            {"EntityThrowable", "ThrowableProjectile"}, {"EntityArrow", "AbstractArrow"}, {"EntityFireball", "AbstractHurtingProjectile"}, {"EntityDragon", "EnderDragon"},
            {"EntityGiantZombie", "Giant"}, {"EntitySnowman", "SnowGolem"}, {"EntityMinecart", "Minecart"}, {"EntityXPOrb", "ExperienceOrb"}, {"EntityEnderCrystal", "EndCrystal"},
            {"EntityTNTPrimed", "PrimedTnt"}, {"EntityLeashKnot", "LeashFenceKnot"}, {"EntityExpBottle", "ThrownExperienceBottle"}, {"EntityEnderPearl", "ThrownEnderpearl"},
            {"EntityEgg", "ThrownEgg"}, {"EntityPotion", "ThrownPotion"}, {"EntityFishHook", "FishingHook"}, {"EntityTippedArrow", "Arrow"}, {"EntityFireworkRocket", "FireworkRocketEntity"},
            {"EntityEnderEye", "EyeOfEnder"}, {"EntityItem", "ItemEntity"}, {"EntityPlayerSP", "LocalPlayer"}, {"EntityPlayerMP", "ServerPlayer"}, {"EntityOtherPlayerMP", "RemotePlayer"},
            {"EntityClientPlayerMP", "LocalPlayer"}, {"EntityPlayer", "Player"}, {"EntityFallingBlock", "FallingBlockEntity"}, {"EntityIronGolem", "IronGolem"}};
        for (String[] e : m) LEGACY_BASES.put(e[0], e[1]);
    }

    /**
     * 1.7.10 - 1.12.2 name every entity class "Entity" + name (EntityZombie, EntityPigZombie, EntityCaveSpider). The tables list the name alone, so the prefix is
     * removed; the few classes whose meaning differs from the stripped name are mapped by LEGACY_BASES (old EntityMob is the hostile base: it must not become
     * the generic "Mob" bucket). Names of newer versions are returned unchanged.
     */
    static String legacy(String n) {
        String m = LEGACY_BASES.get(n);
        if (m != null) return m;
        if (n.length() > 6 && n.startsWith("Entity") && Character.isUpperCase(n.charAt(6))) return n.substring(6);
        return n;
    }

    /** The simple name of `c` and of every superclass below Object, leaf first. Anonymous / array classes give "" (never a match). */
    static String[] chain(Class<?> c) {
        java.util.ArrayList<String> l = new java.util.ArrayList<String>();
        for (Class<?> k = c; k != null && k != Object.class && l.size() < 24; k = k.getSuperclass()) {
            String n = k.getSimpleName();
            l.add(n == null ? "" : legacy(n));
        }
        return l.toArray(new String[0]);
    }

    /** Snapshot.KIND_* for a chain of class names (leaf first), or -1 when the entity is not one of the categories (or the names do not say). */
    static int classifyNames(String[] chain) {
        if (chain == null || chain.length == 0) return -1;
        for (String n : chain) if (EXCLUDED.contains(n)) return -1;
        for (String n : chain) if (XP.contains(n)) return Snapshot.KIND_XP;
        final String leaf = chain[0];
        if (NEUTRAL.contains(leaf)) return Snapshot.KIND_NEUTRAL;
        if (HOSTILE.contains(leaf)) return Snapshot.KIND_HOSTILE;
        if (PASSIVE.contains(leaf)) return Snapshot.KIND_PASSIVE;
        if (PROJECTILE_NAMES.contains(leaf)) return Snapshot.KIND_PROJECTILE;
        // a subclass (a mod's "BossZombie extends Zombie"): the nearest known name up the chain decides, the leaf excluded
        for (int i = 1; i < chain.length; i++) {
            String n = chain[i];
            if (NEUTRAL.contains(n)) return Snapshot.KIND_NEUTRAL;
            if (HOSTILE.contains(n)) return Snapshot.KIND_HOSTILE;
            if (PASSIVE.contains(n)) return Snapshot.KIND_PASSIVE;
            if (PROJECTILE_NAMES.contains(n)) return Snapshot.KIND_PROJECTILE;
        }
        for (String n : chain) if (PROJECTILE_BASES.contains(n)) return Snapshot.KIND_PROJECTILE;
        for (String n : chain) if (HOSTILE_BASES.contains(n)) return Snapshot.KIND_HOSTILE;
        for (String n : chain) if (PASSIVE_BASES.contains(n)) return Snapshot.KIND_PASSIVE;
        for (String n : chain) if (LIVING_BASES.contains(n)) return Snapshot.KIND_OTHER;
        return -1;
    }

    static int classify(Class<?> c) { return c == null ? -1 : classifyNames(chain(c)); }

    // ---- by registry id (EntityTypeId): clients whose class names are obfuscated ----

    /** "WitherSkeleton" / "WitherSkeletonEntity" -> "wither_skeleton". */
    static String snake(String name) {
        if (name.endsWith("Entity") && name.length() > 6) name = name.substring(0, name.length() - 6);
        StringBuilder b = new StringBuilder();
        for (int i = 0; i < name.length(); i++) {
            char ch = name.charAt(i);
            if (Character.isUpperCase(ch) && i > 0 && name.charAt(i - 1) != '_') b.append('_');
            b.append(Character.toLowerCase(ch));
        }
        return b.toString();
    }

    private static Set<String> ids(Set<String> names, String... extra) {
        Set<String> r = new HashSet<String>();
        for (String n : names) r.add(snake(n));
        r.addAll(Arrays.asList(extra));
        return r;
    }

    private static final Set<String> ID_EXCLUDED = ids(EXCLUDED, "player", "item", "item_frame", "glow_item_frame", "painting", "armor_stand", "falling_block", "tnt", "lightning_bolt",
            "area_effect_cloud", "marker", "interaction", "block_display", "item_display", "text_display", "end_crystal", "leash_knot", "evoker_fangs", "ominous_item_spawner",
            "minecart", "chest_minecart", "furnace_minecart", "tnt_minecart", "hopper_minecart", "spawner_minecart", "command_block_minecart");
    private static final Set<String> ID_XP = ids(XP, "experience_orb");
    private static final Set<String> ID_NEUTRAL = ids(NEUTRAL, "zombified_piglin", "spider", "cave_spider", "enderman", "wolf", "iron_golem", "bee", "llama", "trader_llama", "polar_bear",
            "dolphin", "panda", "goat");
    private static final Set<String> ID_HOSTILE = ids(HOSTILE);
    private static final Set<String> ID_PASSIVE = ids(PASSIVE, "mooshroom", "snow_golem", "happy_ghast");
    private static final Set<String> ID_PROJECTILE = ids(PROJECTILE_NAMES, "trident", "ender_pearl", "egg", "fishing_bobber", "potion", "splash_potion", "lingering_potion", "experience_bottle",
            "firework_rocket", "small_fireball", "fireball", "wither_skull", "shulker_bullet", "dragon_fireball", "wind_charge", "breeze_wind_charge", "llama_spit", "eye_of_ender", "arrow",
            "spectral_arrow", "snowball", "wind_charge");

    /**
     * Snapshot.KIND_* for an entity type's registry id ("zombie") and spawn group ("MONSTER", may be null), or -1. The tables decide first (a spider or an
     * enderman is neutral whatever its spawn group says); an id they do not know is placed by its spawn group, so a mob added by a later version is still
     * drawn: MONSTER hostile, any creature / ambient / water group passive, MISC and the rest not reported.
     */
    static int classifyTypeId(String id, String group) {
        if (id == null) return -1;
        if (id.endsWith("_boat") || id.endsWith("_raft") || id.endsWith("minecart") || id.endsWith("_chest_boat")) return -1;
        if (ID_EXCLUDED.contains(id)) return -1;
        if (ID_XP.contains(id)) return Snapshot.KIND_XP;
        if (ID_NEUTRAL.contains(id)) return Snapshot.KIND_NEUTRAL;
        if (ID_HOSTILE.contains(id)) return Snapshot.KIND_HOSTILE;
        if (ID_PASSIVE.contains(id)) return Snapshot.KIND_PASSIVE;
        if (ID_PROJECTILE.contains(id)) return Snapshot.KIND_PROJECTILE;
        if (group == null) return -1;
        if (group.equals("MONSTER")) return Snapshot.KIND_HOSTILE;
        if (group.equals("CREATURE") || group.equals("AMBIENT") || group.equals("AXOLOTLS") || group.startsWith("WATER_") || group.equals("UNDERGROUND_WATER_CREATURE")) return Snapshot.KIND_PASSIVE;
        return -1;
    }

    /** "wither_skeleton" -> "WitherSkeleton" (the class-style label the wire carries); a namespaced id keeps only its path. */
    static String labelOfId(String id) {
        int colon = id.indexOf(':');
        if (colon >= 0) id = id.substring(colon + 1);
        StringBuilder b = new StringBuilder();
        boolean up = true;
        for (int i = 0; i < id.length(); i++) {
            char ch = id.charAt(i);
            if (ch == '_' || ch == '/') { up = true; continue; }
            b.append(up ? Character.toUpperCase(ch) : ch);
            up = false;
        }
        return b.toString();
    }


    /** The class name shown as a label: the leaf's simple name, with a trailing "Entity" removed ("ZombieEntity" -> "Zombie"); "" for anonymous classes. */
    static String label(Class<?> c) {
        String n = c == null ? "" : c.getSimpleName();
        if (n == null) return "";
        if (n.endsWith("Entity") && n.length() > 6) n = n.substring(0, n.length() - 6);
        return n;
    }
}
