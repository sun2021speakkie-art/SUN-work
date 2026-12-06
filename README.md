# Smart Room — ESP32 + Supabase

A static GitHub Pages dashboard for the ESP32 Smart Room project.

## Hardware mapping

- DHT11 data: GPIO 4
- Built-in LED: GPIO 2
- External LED: GPIO 5

## Preview now

The site starts in **Demo mode** while the Supabase placeholders remain unchanged. Demo readings and switches are simulated locally and do not control real hardware.

## Connect Supabase later

1. Choose and activate the Supabase project for Smart Room.
2. In `supabase/schema.sql`, replace `YOUR_OWNER_EMAIL@example.com` with the exact email you will use to sign in, then run the file in the Supabase SQL Editor.
3. In `index.html`, replace:
   - `YOUR_PROJECT_REF` with the project reference in the project URL.
   - `YOUR_SUPABASE_PUBLISHABLE_KEY` with the project's publishable key (or legacy anon key).
4. Enable Email OTP sign-in in Supabase Auth and configure the allowed redirect URL for your GitHub Pages site.
5. Sign in from the dashboard to read the database and save light commands.

**Security:** Never put a Supabase service_role or secret key in this public repository. The schema deliberately has no public anonymous write policies. The ESP32 will be connected through a protected device endpoint in a later phase; the dashboard currently saves commands to the database but does not yet deliver them to the ESP32.

## GitHub Pages

In GitHub, open Settings → Pages, choose **Deploy from a branch**, select `main` and `/ (root)`, then save. The published page will use the repository's GitHub Pages URL.
