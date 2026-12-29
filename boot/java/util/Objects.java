package java.util;
public final class Objects {
  public static boolean equals(Object a, Object b) { return a == b || a != null && a.equals(b); }
  public static int hashCode(Object o) { return o == null ? 0 : o.hashCode(); }
  public static <T> T requireNonNull(T o) {
    if (o == null)
      throw new NullPointerException();
    return o;
  }
}
