// Expo config. Brand wiring per showcase/brand/app/README.md (A-040): icon, adaptive icon, splash light/dark.
// Supabase settings come from the environment at build time (names only, never values in the repo):
//   SUPABASE_URL, SUPABASE_PUBLISHABLE_KEY (the NEW publishable key, not the legacy anon key), CONTACT_EMAIL (Premium contact link).
import type { ExpoConfig } from 'expo/config';

const config: ExpoConfig = {
  name: 'Plant Monitor',
  slug: 'plant-monitor',
  version: '0.1.0',
  scheme: 'plantmonitor',
  orientation: 'portrait',
  icon: './assets/icon-1024.png',
  userInterfaceStyle: 'automatic',
  ios: { bundleIdentifier: 'de.nilwerk.plantmonitor', supportsTablet: false },
  android: {
    package: 'de.nilwerk.plantmonitor',
    adaptiveIcon: { foregroundImage: './assets/adaptive-icon-foreground-1024.png', backgroundColor: '#15181d' },
  },
  web: { favicon: './assets/favicon-48.png', bundler: 'metro' },
  plugins: [
    'expo-font',
    'expo-secure-store',
    // 4.A3b: real BLE setup needs a dev build (native module), not Expo Go.
    'expo-dev-client',
    // BLE only (no SoftAP). neverForLocation: Android 12+ needs no location permission to scan for the sensor.
    ['@orbital-systems/react-native-esp-idf-provisioning', { transport: 'ble', neverForLocation: true, bluetoothAlwaysPermission: 'Plant Monitor uses Bluetooth once to connect your new sensor to Wi-Fi.' }],
    [
      'expo-splash-screen',
      {
        // cropped to the logo. Android 12+ masks the splash icon to a circle (about 192 dp across, 2/3 of the 288 dp canvas; assumed, not
        // device-checked), and the wordmark sits at the bottom of this 388 px wide image. Its far corners are about 262 px from the image
        // centre, so imageWidth 136 dp puts them about 92 dp from the centre, inside the 96 dp radius. Measured on the PNG, not on a device.
        image: './assets/splash-light-logo.png',
        backgroundColor: '#f6f4ef',
        imageWidth: 136,
        dark: { image: './assets/splash-dark-logo.png', backgroundColor: '#101317' },
      },
    ],
  ],
  extra: {
    supabaseUrl: process.env.SUPABASE_URL ?? '',
    supabasePublishableKey: process.env.SUPABASE_PUBLISHABLE_KEY ?? '',
    // Default is Nilwerk's shared mailbox (A-048); CONTACT_EMAIL overrides it, CONTACT_EMAIL= (empty) hides the link.
    contactEmail: process.env.CONTACT_EMAIL ?? 'nilwerk.team@gmail.com',
  },
};

export default config;
