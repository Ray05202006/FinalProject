// Puts the site in public/ online as a new version of the Worker that already
// exists. Unlike `wrangler deploy` this never touches domains or DNS, so a token
// that may only edit this one Worker is enough.
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";

const folder = mkdtempSync(join(tmpdir(), "publish-"));
const report = join(folder, "wrangler.ndjson");
const message = `Commit ${process.env.GITHUB_SHA ?? "unknown"}`;

function wrangler(...words) {
  execFileSync("npx", ["wrangler", ...words], {
    cwd: fileURLToPath(new URL(".", import.meta.url)),
    env: { ...process.env, WRANGLER_OUTPUT_FILE_PATH: report },
    stdio: "inherit",
  });
}

try {
  wrangler("versions", "upload", "--message", message);
  const events = readFileSync(report, "utf8").trim().split("\n").map((row) => JSON.parse(row));
  const { version_id: version } = events.find(({ type }) => type === "version-upload");
  wrangler("versions", "deploy", `${version}@100%`, "--message", message, "--yes");
} finally {
  rmSync(folder, { recursive: true });
}
