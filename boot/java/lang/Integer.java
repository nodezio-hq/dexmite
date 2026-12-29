package java.lang;
public final class Integer extends Number implements Comparable<Integer> {
  @SuppressWarnings({"unchecked"})
  public static final Class<Integer> TYPE = (Class<Integer>) new int[0].getClass().getComponentType();
  public static final int MIN_VALUE = 0x80000000, MAX_VALUE = 0x7fffffff;
  private static final Integer[] small = new Integer[256];
  private final int v;
  public Integer(int i) { v = i; }
  public static Integer valueOf(int i) {
    if (i < -128 || i > 127)
      return new Integer(i);
    Integer r = small[i + 128];
    return r != null ? r : (small[i + 128] = new Integer(i));
  }
  public static Integer valueOf(String s) { return valueOf(parseInt(s)); }
  public int intValue() { return v; }
  public long longValue() { return v; }
  public float floatValue() { return v; }
  public double doubleValue() { return v; }
  public int hashCode() { return v; }
  public boolean equals(Object o) { return o instanceof Integer && ((Integer) o).v == v; }
  public int compareTo(Integer o) { return compare(v, o.v); }
  public static int compare(int a, int b) { return a < b ? -1 : a == b ? 0 : 1; }
  public String toString() { return toString(v); }
  public static String toString(int i) { return Long.toString(i); }
  public static String toString(int i, int radix) { return Long.toString(i, radix); }
  public static String toHexString(int i) { return Long.toString(i & 0xffffffffL, 16); }
  public static String toBinaryString(int i) { return Long.toString(i & 0xffffffffL, 2); }
  public static int parseInt(String s) { return parseInt(s, 10); }
  public static int parseInt(String s, int radix) {
    long v = Long.parseLong(s, radix);
    if (v != (int) v)
      throw new NumberFormatException("For input string: \"" + s + "\"");
    return (int) v;
  }
  public static int bitCount(int i) {
    int n = 0;
    while (i != 0) {
      i &= i - 1;
      n++;
    }
    return n;
  }
  public static int max(int a, int b) { return a > b ? a : b; }
}
