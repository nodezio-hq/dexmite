package android.util;
public final class Log {
  public static int d(String t, String m) { return p("D", t, m); }
  public static int i(String t, String m) { return p("I", t, m); }
  public static int v(String t, String m) { return p("V", t, m); }
  public static int w(String t, String m) { return p("W", t, m); }
  public static int e(String t, String m) { return p("E", t, m); }
  public static int e(String t, String m, Throwable x) { return p("E", t, m + "\n" + x); }
  private static int p(String l, String t, String m) {
    System.out.println(l + "/" + t + ": " + m);
    return 0;
  }
}
