package java.io;
public class PrintStream {
  private native void write(String s);
  public void print(Object o) { write(String.valueOf(o)); }
  public void print(String s) { write(s); }
  public void print(char c) { write(String.valueOf(c)); }
  public void print(int v) { write(String.valueOf(v)); }
  public void print(long v) { write(String.valueOf(v)); }
  public void print(float v) { write(String.valueOf(v)); }
  public void print(double v) { write(String.valueOf(v)); }
  public void print(boolean v) { write(String.valueOf(v)); }
  public void println() { write("\n"); }
  public void println(Object o) { write(String.valueOf(o) + "\n"); }
  public void println(String s) { write(s + "\n"); }
  public void println(char c) { write(c + "\n"); }
  public void println(int v) { write(v + "\n"); }
  public void println(long v) { write(v + "\n"); }
  public void println(float v) { write(v + "\n"); }
  public void println(double v) { write(v + "\n"); }
  public void println(boolean v) { write(v + "\n"); }
}
