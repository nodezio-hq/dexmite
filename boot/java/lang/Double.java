package java.lang;
public final class Double extends Number implements Comparable<Double> {
  @SuppressWarnings({"unchecked"})
  public static final Class<Double> TYPE = (Class<Double>) new double[0].getClass().getComponentType();
  public static final double MAX_VALUE = 0x1.fffffffffffffP+1023, NaN = 0.0 / 0.0,
                             POSITIVE_INFINITY = 1.0 / 0.0, NEGATIVE_INFINITY = -1.0 / 0.0;
  private final double v;
  public Double(double f) { v = f; }
  public static Double valueOf(double f) { return new Double(f); }
  public int intValue() { return (int) v; }
  public long longValue() { return (long) v; }
  public float floatValue() { return (float) v; }
  public double doubleValue() { return v; }
  public int hashCode() {
    long b = doubleToLongBits(v);
    return (int) (b ^ b >>> 32);
  }
  public boolean equals(Object o) {
    return o instanceof Double && doubleToLongBits(((Double) o).v) == doubleToLongBits(v);
  }
  public int compareTo(Double o) { return compare(v, o.v); }
  public static int compare(double a, double b) {
    if (a < b)
      return -1;
    if (a > b)
      return 1;
    return Long.compare(doubleToLongBits(a), doubleToLongBits(b));
  }
  public String toString() { return toString(v); }
  public static native String toString(double d);
  public static native double parseDouble(String s);
  public static native long doubleToLongBits(double d);
  public static native double longBitsToDouble(long l);
  public static boolean isNaN(double f) { return f != f; }
}
