import os

Import("env")

# Builds the web interface before the firmware, so interface/dist/_esp32/static_files.h is current.
INTERFACE_DIR = os.path.join(env.subst("$PROJECT_DIR"), "interface")


def run(command):
  # env.Execute returns the exit code instead of raising, so check it.
  if env.Execute(f'cd "{INTERFACE_DIR}" && {command}') != 0:
    print(f"Error building interface: `{command}` failed")
    env.Exit(1)


print("Building interface with bun")
run("bun install --frozen-lockfile")
run("bun run build")
