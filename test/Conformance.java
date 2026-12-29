import java.util.*;
/** Prints the same thing on a real JVM and on Dexmite; `make test` diffs the two. */
public class Conformance {
  enum Shape {
    ROUND,
    FLAT;
    Shape other() { return this == ROUND ? FLAT : ROUND; }
  }
  interface Greeter {
    String name();
    default String greet() { return "halo " + name(); }
  }
  static abstract class Animal implements Greeter {
    static int made;
    Animal() { made++; }
    public String toString() { return greet() + "/" + sound(); }
    abstract String sound();
  }
  static class Cat extends Animal {
    public String name() { return "kucing"; }
    String sound() { return "meong"; }
  }
  static class Lion extends Cat {
    public String name() { return "singa"; }
    String sound() { return super.sound().toUpperCase(); }
    public String greet() { return "AUM"; }
  }
  static long fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
  static int fin(int x) {
    try {
      if (x == 0)
        throw new IllegalStateException("nol");
      return 10 / (x - 1);
    } catch (IllegalStateException e) {
      return -1;
    } catch (ArithmeticException e) {
      return -2;
    } finally {
      System.out.print("[f]");
    }
  }
  static int deep(int n) { return deep(n + 1) + 1; }
  static void p(Object o) { System.out.println(o); }
  public static void main(String[] a) {
    int mx = Integer.MAX_VALUE, mn = Integer.MIN_VALUE;
    long lm = Long.MIN_VALUE;
    p(mx + 1);
    p(mn / -1);
    p(mn % -1);
    p(-7 / 2 + " " + -7 % 2 + " " + (-7 >> 1) + " " + (-7 >>> 28) + " " + (1 << 33));
    p(lm / -1);
    p(lm);
    p(-7L % 3 + " " + (-7L >>> 60) + " " + (1L << 65));
    p((int) 3e10 + " " + (long) -1e30 + " " + (int) Double.NaN + " " + (byte) 200 + " " + (char) 65601 + " "
        + (short) 40000);
    double[] ds = {1, 0.1, 100, 1234567.0, 12345678.9, 1e-3, 9.99e-4, 1.0 / 3, 1e300, -2.5e-10,
        123456789012.0, Math.PI, -0.0, 0.1 + 0.2};
    for (double d : ds) System.out.print(d + " ");
    p("");
    float[] fs = {1.1f, 3.4e10f, 0.333333343f, 16777216f, 1e-5f};
    for (float f : fs) System.out.print(f + " ");
    p("");
    p(5.5 % 2 + " " + 7f / 2 + " " + Math.sqrt(2) + " " + Math.round(-2.5) + " " + Math.round(2.5f) + " "
        + Math.floor(-1.1) + " " + (Double.NaN > 1) + (Double.NaN < 1));
    p(fib(20));
    p(fin(0) + " " + fin(1) + " " + fin(6));
    Animal[] zoo = {new Cat(), new Lion()};
    for (Animal z : zoo) p(z);
    p(Animal.made + " " + (zoo[1] instanceof Cat) + " " + (zoo[0] instanceof Lion));
    p(Shape.ROUND.other() + " " + Shape.values().length + " " + Shape.FLAT.ordinal());
    switch (Shape.FLAT) {
      case ROUND:
        p("r");
        break;
      case FLAT:
        p("datar");
    }
    for (String s : new String[] {"satu", "dua", "x"}) switch (s) {
        case "satu":
          p(1);
          break;
        case "dua":
          p(2);
          break;
        default:
          p("?");
      }
    for (int i : new int[] {0, 1, 2, 1000, -5}) switch (i) {
        case 0:
        case 1:
        case 2:
          System.out.print("kecil ");
          break;
        case 1000:
          System.out.print("seribu ");
          break;
        default:
          p("lain");
      }
    try {
      Object o = "s";
      Integer i = (Integer) o;
    } catch (ClassCastException e) {
      p("cce");
    }
    try {
      int[] z = new int[2];
      z[2] = 1;
    } catch (ArrayIndexOutOfBoundsException e) {
      p("aioobe");
    }
    try {
      String s = null;
      s.length();
    } catch (NullPointerException e) {
      p("npe");
    }
    try {
      deep(0);
    } catch (StackOverflowError e) {
      p("soe");
    }
    try {
      Object[] o = new String[1];
      o[0] = 1;
    } catch (ArrayStoreException e) {
      p("ase");
    }
    try {
      Integer.parseInt("12x");
    } catch (NumberFormatException e) {
      p(e.getMessage());
    }
    try {
      throw new RuntimeException("luar", new Exception("dalam"));
    } catch (RuntimeException e) {
      p(e + " <- " + e.getCause());
    }
    String s = "Halo, Dünia! ";
    p(s.trim().length() + s.substring(6, 11) + s.indexOf("Dü") + s.replace("a", "aa") + s.toUpperCase()
        + s.hashCode() + s.contains("nia") + "b".compareTo("a") + s.replace('a', 'o'));
    p(new StringBuilder("abc")
            .append(1)
            .append('x')
            .append(2.5)
            .append(true)
            .append((Object) null)
            .reverse());
    p(Integer.toHexString(-1) + " " + Integer.toBinaryString(10) + " " + Integer.parseInt("-2147483648") + " "
        + Long.parseLong("9223372036854775807") + " " + Double.parseDouble("2.50"));
    Random r = new Random(42);
    p(r.nextInt() + " " + r.nextInt(100) + " " + r.nextInt(64) + " " + r.nextDouble() + " " + r.nextLong()
        + " " + r.nextFloat() + " " + r.nextBoolean());
    Map<String, Integer> m = new HashMap<>();
    for (int i = 0; i < 40; i++) m.put("k" + i * 7 % 50, i);
    m.remove("k7");
    p(m);
    p(m.get("k14") + " " + m.get("zz") + " " + m.size() + " " + m.getOrDefault("q", 9));
    List<Integer> l = new ArrayList<>();
    for (int i = 0; i < 20; i++) l.add(i * 37 % 23);
    Collections.sort(l);
    p(l);
    l.remove(Integer.valueOf(5));
    l.remove(0);
    l.sort(new Comparator<Integer>() {
      public int compare(Integer x, Integer y) { return y - x; }
    });
    p(l);
    p(new HashSet<>(Arrays.asList("b", "a", "b")));
    int[] v = {5, 3, 9, -1, 7};
    int[] w = v.clone();
    Arrays.sort(v);
    p(Arrays.toString(v) + Arrays.toString(w));
    int[][] g = new int[3][4];
    g[2][3] = 8;
    long[] lo = {1L << 40, -2};
    p(g[2][3] + g[0].length + " " + lo[0] + lo[1]);
    long h = 0;
    for (int i = 0; i < 200000; i++) {
      Object[] junk = {new int[8], "x" + i};
      h = h * 31 + junk[1].hashCode();
    }
    p(h); // forces many GCs
    boolean[] c = new boolean[20000];
    int primes = 0;
    for (int i = 2; i < c.length; i++)
      if (!c[i]) {
        primes++;
        for (int j = i * 2; j < c.length; j += i) c[j] = true;
      }
    p(primes);
    p(zoo.getClass().getName() + " " + new Lion().getClass().getSimpleName() + " " + int[].class.getName()
        + " " + String.class);
  }
}
