package java.util;
public class Random {
  private long s;
  public Random() { this(System.nanoTime() ^ System.currentTimeMillis()); }
  public Random(long seed) { s = (seed ^ 0x5DEECE66DL) & (1L << 48) - 1; }
  protected int next(int b) {
    s = s * 0x5DEECE66DL + 0xBL & (1L << 48) - 1;
    return (int) (s >>> 48 - b);
  }
  public int nextInt() { return next(32); }
  public int nextInt(int n) {
    if (n <= 0)
      throw new IllegalArgumentException("bound must be positive");
    int r = next(31), m = n - 1;
    if ((n & m) == 0)
      return (int) (n * (long) r >> 31);
    for (int u = r; u - (r = u % n) + m < 0; u = next(31));
    return r;
  }
  public long nextLong() { return ((long) next(32) << 32) + next(32); }
  public boolean nextBoolean() { return next(1) != 0; }
  public float nextFloat() { return next(24) / (float) (1 << 24); }
  public double nextDouble() { return (((long) next(26) << 27) + next(27)) * (1.0 / (1L << 53)); }
}
