package java.lang;
public final class String implements CharSequence, Comparable<String>, java.io.Serializable {
  private final char[] v; // must stay the only instance field: the VM writes it
  public String() { v = new char[0]; }
  public String(String s) { v = s.v; }
  public String(char[] c) { this(c, 0, c.length); }
  public String(char[] c, int off, int n) {
    v = new char[n];
    System.arraycopy(c, off, v, 0, n);
  }
  public int length() { return v.length; }
  public boolean isEmpty() { return v.length == 0; }
  public char charAt(int i) {
    if (i < 0 || i >= v.length)
      throw new StringIndexOutOfBoundsException("index " + i + ", length " + v.length);
    return v[i];
  }
  public char[] toCharArray() { return v.clone(); }
  public String toString() { return this; }
  public int hashCode() {
    int h = 0;
    char[] a = v;
    for (int i = 0; i < a.length; i++) h = 31 * h + a[i];
    return h;
  }
  public boolean equals(Object o) {
    if (this == o)
      return true;
    if (!(o instanceof String))
      return false;
    char[] a = v, b = ((String) o).v;
    if (a.length != b.length)
      return false;
    for (int i = 0; i < a.length; i++)
      if (a[i] != b[i])
        return false;
    return true;
  }
  public boolean equalsIgnoreCase(String s) { return s != null && toLowerCase().equals(s.toLowerCase()); }
  public int compareTo(String s) {
    char[] a = v, b = s.v;
    int n = Math.min(a.length, b.length);
    for (int i = 0; i < n; i++)
      if (a[i] != b[i])
        return a[i] - b[i];
    return a.length - b.length;
  }
  public String substring(int a) { return substring(a, v.length); }
  public String substring(int a, int b) {
    if (a < 0 || b > v.length || a > b)
      throw new StringIndexOutOfBoundsException("begin " + a + ", end " + b + ", length " + v.length);
    return a == 0 && b == v.length ? this : new String(v, a, b - a);
  }
  public CharSequence subSequence(int a, int b) { return substring(a, b); }
  public int indexOf(int c) { return indexOf(c, 0); }
  public int indexOf(int c, int from) {
    for (int i = Math.max(from, 0); i < v.length; i++)
      if (v[i] == c)
        return i;
    return -1;
  }
  public int lastIndexOf(int c) {
    for (int i = v.length - 1; i >= 0; i--)
      if (v[i] == c)
        return i;
    return -1;
  }
  public int indexOf(String s) { return indexOf(s, 0); }
  public int indexOf(String s, int from) {
    for (int i = Math.max(from, 0); i <= v.length - s.v.length; i++)
      if (startsWith(s, i))
        return i;
    return -1;
  }
  public boolean contains(CharSequence s) { return indexOf(s.toString()) >= 0; }
  public boolean startsWith(String s) { return startsWith(s, 0); }
  public boolean startsWith(String s, int o) {
    if (o < 0 || o + s.v.length > v.length)
      return false;
    for (int i = 0; i < s.v.length; i++)
      if (v[o + i] != s.v[i])
        return false;
    return true;
  }
  public boolean endsWith(String s) { return startsWith(s, v.length - s.v.length); }
  public String concat(String s) { return this + s; }
  public String trim() {
    int a = 0, b = v.length;
    while (a < b && v[a] <= ' ') a++;
    while (b > a && v[b - 1] <= ' ') b--;
    return substring(a, b);
  }
  public String replace(char x, char y) {
    char[] c = v.clone();
    for (int i = 0; i < c.length; i++)
      if (c[i] == x)
        c[i] = y;
    return new String(c);
  }
  public String replace(CharSequence x, CharSequence y) {
    String s = x.toString();
    StringBuilder b = new StringBuilder();
    int i = 0;
    if (s.isEmpty()) {
      b.append(y);
      for (; i < v.length; i++) b.append(v[i]).append(y);
      return b.toString();
    }
    for (int j; (j = indexOf(s, i)) >= 0; i = j + s.length()) b.append(substring(i, j)).append(y);
    return b.append(substring(i)).toString();
  }
  public String toLowerCase() {
    char[] c = v.clone();
    for (int i = 0; i < c.length; i++) c[i] = Character.toLowerCase(c[i]);
    return new String(c);
  }
  public String toUpperCase() {
    char[] c = v.clone();
    for (int i = 0; i < c.length; i++) c[i] = Character.toUpperCase(c[i]);
    return new String(c);
  }
  public static String join(CharSequence sep, Iterable<? extends CharSequence> it) {
    StringBuilder b = new StringBuilder();
    boolean f = true;
    for (CharSequence s : it) {
      if (!f)
        b.append(sep);
      f = false;
      b.append(s);
    }
    return b.toString();
  }
  public static String valueOf(Object o) { return o == null ? "null" : o.toString(); }
  public static String valueOf(char c) { return new String(new char[] {c}); }
  public static String valueOf(char[] c) { return new String(c); }
  public static String valueOf(int i) { return Integer.toString(i); }
  public static String valueOf(long i) { return Long.toString(i); }
  public static String valueOf(float f) { return Float.toString(f); }
  public static String valueOf(double d) { return Double.toString(d); }
  public static String valueOf(boolean b) { return b ? "true" : "false"; }
}
