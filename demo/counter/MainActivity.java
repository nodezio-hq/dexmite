package counter;
import android.app.Activity;
import android.graphics.Color;
import android.os.*;
import android.view.*;
import android.widget.*;

public class MainActivity extends Activity {
  private int count;

  @Override
  protected void onCreate(Bundle b) {
    super.onCreate(b);
    LinearLayout root = new LinearLayout(this);
    root.setOrientation(LinearLayout.VERTICAL);
    root.setGravity(Gravity.CENTER);
    root.setPadding(24, 24, 24, 24);
    root.setBackgroundColor(Color.parseColor("#101418"));

    TextView title = new TextView(this);
    title.setText("Hello from\nDexmite!");
    title.setTextSize(24);
    title.setTextColor(Color.parseColor("#3DDC84"));
    title.setGravity(Gravity.CENTER);
    root.addView(title);

    final TextView number = new TextView(this);
    number.setText("0");
    number.setTextSize(80);
    number.setTextColor(Color.WHITE);
    number.setGravity(Gravity.CENTER);
    number.setPadding(0, 48, 0, 48);
    root.addView(number);

    LinearLayout row = new LinearLayout(this);
    row.addView(button("-1", "#37474F", new View.OnClickListener() {
      @Override
      public void onClick(View v) {
        number.setText(String.valueOf(--count));
      }
    }));
    row.addView(button("+1", "#1B8A4B", new View.OnClickListener() {
      @Override
      public void onClick(View v) {
        number.setText(String.valueOf(++count));
        if (count % 5 == 0)
          Toast.makeText(MainActivity.this, "Nice, " + count + "!", Toast.LENGTH_SHORT).show();
      }
    }));
    root.addView(row);
    setContentView(root);
  }

  private Button button(String text, String color, View.OnClickListener l) {
    Button b = new Button(this);
    b.setText(text);
    b.setTextSize(24);
    b.setTextColor(Color.WHITE);
    b.setBackgroundColor(Color.parseColor(color));
    b.setOnClickListener(l);
    LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(0, 72, 1);
    p.setMargins(8, 0, 8, 0);
    b.setLayoutParams(p);
    return b;
  }
}
