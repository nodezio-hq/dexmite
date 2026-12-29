package android.app;
import android.view.*;
public class Activity extends android.content.Context {
  public View root;
  private CharSequence title = "";
  protected void onCreate(android.os.Bundle b) {}
  protected void onStart() {}
  protected void onResume() {}
  public final void lifecycle(int s) {
    if (s == 0)
      onCreate(null);
    else if (s == 1)
      onStart();
    else
      onResume();
  }
  public void setContentView(View v) {
    root = v;
    dexmite.Screen.relayout = true;
  }
  public void setContentView(View v, ViewGroup.LayoutParams p) {
    v.setLayoutParams(p);
    setContentView(v);
  }
  public <T extends View> T findViewById(int id) { return root == null ? null : root.<T>findViewById(id); }
  public void setTitle(CharSequence t) { title = t; }
  public CharSequence getTitle() { return title; }
  public final void runOnUiThread(Runnable r) { r.run(); }
  public void finish() { System.exit(0); }
}
