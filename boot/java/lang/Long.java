package java.lang;
public final class Long extends Number implements Comparable<Long> {
  @SuppressWarnings({"unchecked"})
  public static final Class<Long> TYPE = (Class<Long>) new long[0].getClass().getComponentType();
  public static final long MIN_VALUE = 0x8000000000000000L, MAX_VALUE = 0x7fffffffffffffffL;
  private final long v;
  public Long(long i) { v = i; }
  public static Long valueOf(long i) { return new Long(i); }
  public int intValue() { return (int) v; }
  public long longValue() { return v; }
  public float floatValue() { return v; }
  public double doubleValue() { return v; }
  public int hashCode() { return (int) (v ^ v >>> 32); }
  public boolean equals(Object o) { return o instanceof Long && ((Long) o).v == v; }
  public int compareTo(Long o) { return compare(v, o.v); }
  public static int compare(long a, long b) { return a < b ? -1 : a == b ? 0 : 1; }
  public String toString() { return toString(v); }
  public static String toString(long i) { return toString(i, 10); }
  public static String toString(long i, int radix) {
    char[] b = new char[65];
    int p = 65;
    boolean neg = i < 0;
    if (!neg)
      i = -i;
    do {
      int d = (int) -(i % radix);
      b[--p] = (char) (d < 10 ? '0' + d : 'a' + d - 10);
      i /= radix;
    } while (i != 0);
    if (neg)
      b[--p] = '-';
    return new String(b, p, 65 - p);
  }
  public static long parseLong(String s) { return parseLong(s, 10); }
  public static long parseLong(String s, int radix) {
    if (s == null)
      throw new NumberFormatException("null");
    int n = s.length(), i = 0;
    boolean neg = false;
    long r = 0;
    if (n > 0 && (s.charAt(0) == '-' || s.charAt(0) == '+')) {
      neg = s.charAt(0) == '-';
      i = 1;
    }
    if (i >= n)
      throw new NumberFormatException("For input string: \"" + s + "\"");
    long lim = neg ? MIN_VALUE : -MAX_VALUE;
    for (; i < n; i++) {
      int d = Character.digit(s.charAt(i), radix);
      if (d < 0 || r < lim / radix || r * radix < lim + d)
        throw new NumberFormatException("For input string: \"" + s + "\"");
      r = r * radix - d;
    }
    return neg ? r : -r;
  }
}
