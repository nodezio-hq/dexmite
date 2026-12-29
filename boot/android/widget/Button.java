package android.widget;
import android.view.Gravity;
public class Button extends TextView {
  public Button(android.content.Context c) {
    super(c);
    setGravity(Gravity.CENTER);
    setPadding(20, 14, 20, 14);
    setBackgroundColor(0xffd6d7d7);
    setCorner(8);
    clickable();
  }
  private void clickable() { setOnClickListener(null); }
}
