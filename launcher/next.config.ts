import type { NextConfig } from "next";

// The launcher ships as plain files inside the program: there is no server.
const config: NextConfig = {
  output: "export",
  images: { unoptimized: true },
  devIndicators: false,
  turbopack: { root: __dirname },
};
export default config;
