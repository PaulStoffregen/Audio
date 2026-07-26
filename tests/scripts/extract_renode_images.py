import subprocess
from pathlib import Path

Import("env")


def extract_runtime_images(target, source, env):
    project_dir = Path(env.subst("$PROJECT_DIR"))
    elf_path = project_dir / str(target[0])
    objcopy = env.subst("$OBJCOPY")

    for section, suffix in ((".text.itcm", "itcm"), (".data", "data")):
        output_path = elf_path.with_suffix(f".{suffix}.bin")
        subprocess.run(
            [objcopy, "-O", "binary", f"--only-section={section}", str(elf_path), str(output_path)],
            check=True,
        )
        if not output_path.is_file():
            raise RuntimeError(f"objcopy did not create {output_path}")


env.AddPostAction("$BUILD_DIR/${PROGNAME}.elf", extract_runtime_images)