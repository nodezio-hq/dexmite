package java.lang;
public final class System {
  public static final java.io.PrintStream out = new java.io.PrintStream(), err = out;
  public static native void arraycopy(Object s, int sp, Object d, int dp, int n);
  public static native long currentTimeMillis();
  public static native long nanoTime();
  public static native void gc();
  public static native void exit(int c);
  public static native int identityHashCode(Object o);
}
