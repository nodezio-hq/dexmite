package java.lang;
public final class Character implements Comparable<Character> {
  @SuppressWarnings({"unchecked"})
  public static final Class<Character> TYPE = (Class<Character>) new char[0].getClass().getComponentType();
  private final char v;
  public Character(char c) { v = c; }
  public static Character valueOf(char c) { return new Character(c); }
  public char charValue() { return v; }
  public int hashCode() { return v; }
  public boolean equals(Object o) { return o instanceof Character && ((Character) o).v == v; }
  public String toString() { return String.valueOf(v); }
  public int compareTo(Character o) { return v - o.v; }
  public static boolean isDigit(char c) { return c >= '0' && c <= '9'; }
  public static boolean isLetter(char c) {
    return c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z' || c >= 0xc0 && c != 0xd7 && c != 0xf7;
  }
  public static boolean isLetterOrDigit(char c) { return isLetter(c) || isDigit(c); }
  public static boolean isWhitespace(char c) { return c == ' ' || c >= 9 && c <= 13 || c >= 28 && c <= 31; }
  public static boolean isUpperCase(char c) { return c != toLowerCase(c); }
  public static boolean isLowerCase(char c) { return c != toUpperCase(c); }
  public static char toLowerCase(char c) {
    return c >= 'A' && c <= 'Z' || c >= 0xc0 && c <= 0xde && c != 0xd7 ? (char) (c + 32) : c;
  }
  public static char toUpperCase(char c) {
    return c >= 'a' && c <= 'z' || c >= 0xe0 && c <= 0xfe && c != 0xf7 ? (char) (c - 32) : c;
  }
  public static int digit(char c, int radix) {
    int d = c >= '0' && c <= '9' ? c - '0'
        : c >= 'a' && c <= 'z'   ? c - 'a' + 10
        : c >= 'A' && c <= 'Z'   ? c - 'A' + 10
                                 : -1;
    return d < radix ? d : -1;
  }
}
