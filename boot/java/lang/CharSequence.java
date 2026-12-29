package java.lang;
public interface CharSequence {
  int length();
  char charAt(int i);
  String toString();
  CharSequence subSequence(int a, int b);
}
