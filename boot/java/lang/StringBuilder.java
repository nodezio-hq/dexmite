package java.lang;
public final class StringBuilder implements CharSequence {
  private char[] v;
  private int n;
  public StringBuilder() { v = new char[16]; }
  public StringBuilder(int cap) { v = new char[cap]; }
  public StringBuilder(String s) {
    v = new char[s.length() + 16];
    append(s);
  }
  private void room(int k) {
    if (n + k > v.length) {
      char[] c = new char[Math.max(v.length * 2 + 2, n + k)];
      System.arraycopy(v, 0, c, 0, n);
      v = c;
    }
  }
  public StringBuilder append(String s) {
    if (s == null)
      s = "null";
    char[] c = s.toCharArray();
    room(c.length);
    System.arraycopy(c, 0, v, n, c.length);
    n += c.length;
    return this;
  }
  public StringBuilder append(CharSequence s) { return append(String.valueOf(s)); }
  public StringBuilder append(Object o) { return append(String.valueOf(o)); }
  public StringBuilder append(char c) {
    room(1);
    v[n++] = c;
    return this;
  }
  public StringBuilder append(int i) { return append(Integer.toString(i)); }
  public StringBuilder append(long i) { return append(Long.toString(i)); }
  public StringBuilder append(float f) { return append(Float.toString(f)); }
  public StringBuilder append(double d) { return append(Double.toString(d)); }
  public StringBuilder append(boolean b) { return append(b ? "true" : "false"); }
  public StringBuilder insert(int at, String s) {
    String t = toString();
    n = 0;
    return append(t.substring(0, at)).append(s).append(t.substring(at));
  }
  public StringBuilder insert(int at, char c) { return insert(at, String.valueOf(c)); }
  public StringBuilder deleteCharAt(int i) {
    System.arraycopy(v, i + 1, v, i, n - i - 1);
    n--;
    return this;
  }
  public StringBuilder reverse() {
    for (int i = 0, j = n - 1; i < j; i++, j--) {
      char c = v[i];
      v[i] = v[j];
      v[j] = c;
    }
    return this;
  }
  public void setLength(int k) {
    if (k > n) {
      room(k - n);
      for (int i = n; i < k; i++) v[i] = 0;
    }
    n = k;
  }
  public void setCharAt(int i, char c) { v[i] = c; }
  public int length() { return n; }
  public char charAt(int i) {
    if (i < 0 || i >= n)
      throw new StringIndexOutOfBoundsException("index " + i + ",length " + n);
    return v[i];
  }
  public CharSequence subSequence(int a, int b) { return toString().substring(a, b); }
  public String toString() { return new String(v, 0, n); }
}
