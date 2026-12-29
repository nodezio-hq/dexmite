package java.lang;
public final class Float extends Number implements Comparable<Float> {
  @SuppressWarnings({"unchecked"})
  public static final Class<Float> TYPE = (Class<Float>) new float[0].getClass().getComponentType();
  public static final float MAX_VALUE = 0x1.fffffeP+127f, NaN = 0f / 0f;
  private final float v;
  public Float(float f) { v = f; }
  public static Float valueOf(float f) { return new Float(f); }
  public int intValue() { return (int) v; }
  public long longValue() { return (long) v; }
  public float floatValue() { return v; }
  public double doubleValue() { return v; }
  public int hashCode() { return floatToIntBits(v); }
  public boolean equals(Object o) {
    return o instanceof Float && floatToIntBits(((Float) o).v) == floatToIntBits(v);
  }
  public int compareTo(Float o) { return compare(v, o.v); }
  public static int compare(float a, float b) { return Double.compare(a, b); }
  public String toString() { return toString(v); }
  public static native String toString(float f);
  public static native int floatToIntBits(float f);
  public static native float intBitsToFloat(int i);
  public static float parseFloat(String s) { return (float) Double.parseDouble(s); }
  public static boolean isNaN(float f) { return f != f; }
}
