package mcradar;

import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.lang.reflect.Modifier;
import java.util.HashMap;
import java.util.Map;
import java.util.regex.Pattern;

/**
 * Entity categories for clients whose class names are obfuscated (vanilla, or Fabric's "class_1642"): since 1.13 every entity holds its EntityType, and an
 * EntityType prints its registry key ("entity.minecraft.zombie") from toString(). That string and the spawn-group enum constant name ("MONSTER") are data,
 * not identifiers, so they survive every mapping. Found by structure, like everything else here: the one reference field of the entity whose class
 * declares its own toString() and whose text looks like such a key. Nothing is called but toString() and Enum.name(); the field is learned once per class.
 *
 * The id feeds EntityKinds.classifyTypeId. Clients before 1.13 have no EntityType; their class names are readable anyway (Forge MCP names).
 */
final class EntityTypeId {
    private EntityTypeId() { }

    private static final Pattern KEY = Pattern.compile("^entity\\.([a-z0-9_.-]{1,40})\\.([a-z0-9_./-]{1,60})$");
    private static final Object NONE = new Object();
    private static final Map<Class<?>, Object> FIELD = new HashMap<Class<?>, Object>();      // Class -> Field of the type object, or NONE
    private static final Map<Class<?>, Object> CATEGORY = new HashMap<Class<?>, Object>();   // EntityType class -> Field (the spawn-group enum), or NONE
    private static final int MAX_FIELDS = 80;

    /** {registry id such as "zombie", spawn group name such as "MONSTER" or null}; null when this client has no readable entity type. */
    static synchronized String[] read(Object entity) {
        if (entity == null) return null;
        Class<?> c = entity.getClass();
        Object f = FIELD.get(c);
        try {
            if (f == null) {
                f = find(entity);
                FIELD.put(c, f == null ? NONE : f);
            }
            if (f == NONE) return null;
            Object type = ((Field) f).get(entity);
            if (type == null) return null;
            String id = idOf(type);
            return id == null ? null : new String[] {id, category(type)};
        } catch (Throwable t) { return null; }
    }

    /** "entity.minecraft.zombie" -> "zombie"; "entity.mymod.boss" -> "mymod:boss" is not needed: only vanilla ids are in the tables, other ids keep their namespace. */
    static String idOf(Object type) {
        try {
            String s = type.toString();
            java.util.regex.Matcher m = KEY.matcher(s);
            if (!m.matches()) return null;
            return m.group(1).equals("minecraft") ? m.group(2) : m.group(1) + ":" + m.group(2);
        } catch (Throwable t) { return null; }
    }

    private static Object find(Object entity) {
        int n = 0;
        for (Class<?> k = entity.getClass(); k != null && k != Object.class && !Probe.isJdkish(k); k = k.getSuperclass()) {
            for (Field f : k.getDeclaredFields()) {
                if (Modifier.isStatic(f.getModifiers()) || f.getType().isPrimitive() || f.getType().isArray() || f.getType() == String.class) continue;
                if (++n > MAX_FIELDS) return null;
                Class<?> t = f.getType();
                if (Probe.isJdkish(t) || !declaresToString(t)) continue;           // the declared type: EntityType itself, so no object has to be touched to rule a field out
                try {
                    f.setAccessible(true);
                    Object v = f.get(entity);
                    if (v != null && idOf(v) != null) return f;
                } catch (Throwable ignored) { }
            }
        }
        return null;
    }

    private static boolean declaresToString(Class<?> t) {
        try { Method m = t.getDeclaredMethod("toString"); return !Modifier.isStatic(m.getModifiers()); } catch (Throwable e) { return false; }
    }

    /** The name of the enum constant in the type's one spawn-group field ("MONSTER", "CREATURE", ...), or null. */
    private static String category(Object type) {
        try {
            Class<?> c = type.getClass();
            Object f = CATEGORY.get(c);
            if (f == null) {
                f = NONE;
                for (Field x : c.getDeclaredFields()) {
                    if (Modifier.isStatic(x.getModifiers()) || !x.getType().isEnum()) continue;
                    boolean group = false;
                    for (Object k : x.getType().getEnumConstants()) { String nm = ((Enum<?>) k).name(); if (nm.equals("MONSTER") || nm.equals("CREATURE")) group = true; }
                    if (group) { x.setAccessible(true); f = x; break; }
                }
                CATEGORY.put(c, f);
            }
            if (f == NONE) return null;
            Object v = ((Field) f).get(type);
            return v == null ? null : ((Enum<?>) v).name();
        } catch (Throwable t) { return null; }
    }

    /** For tests: forget what was learned. */
    static synchronized void reset() { FIELD.clear(); CATEGORY.clear(); }
}
