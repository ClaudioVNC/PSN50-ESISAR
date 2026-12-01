import argparse
import os
from pathlib import Path
import subprocess
import tempfile

from PIL import Image


def main():
    parser = argparse.ArgumentParser(description="Simulate the HLS Sobel filter on an image.")
    parser.add_argument("input", type=Path, help="Input image")
    parser.add_argument("output", type=Path, help="Output image")
    args = parser.parse_args()

    if args.input.resolve() == args.output.resolve():
        parser.error("Input and output must be different files.")

    compiler = Path(r"C:\msys64\ucrt64\bin\g++.exe")
    headers = Path.home() / "Documents" / "hls-simulacao" / "HLS_arbitrary_Precision_Types" / "include"
    simulation = Path(__file__).resolve().parent
    if not compiler.is_file():
        parser.error(f"Compiler not found: {compiler}")
    if not (headers / "ap_int.h").is_file():
        parser.error(f"Xilinx simulation headers not found: {headers}")

    with Image.open(args.input) as source:
        image = source.convert("RGB")
    width, height = image.size

    environment = os.environ.copy()
    environment["PATH"] = str(compiler.parent) + os.pathsep + environment.get("PATH", "")
    with tempfile.TemporaryDirectory(prefix="sobel-simulation-") as directory:
        executable = Path(directory) / "sobel_image_test.exe"
        subprocess.run(
            [
                str(compiler), "-std=c++11", "-O2",
                "-I", str(simulation), "-I", str(headers),
                str(simulation / "sobel_image_test.cpp"),
                str(simulation.parent / "sobel_filter.cpp"),
                "-o", str(executable),
            ],
            check=True,
            env=environment,
        )
        result = subprocess.run(
            [str(executable), str(width), str(height)],
            input=image.tobytes(),
            stdout=subprocess.PIPE,
            check=True,
            env=environment,
        )
    if len(result.stdout) != width * height * 3:
        raise RuntimeError("The filter returned an unexpected number of bytes.")
    Image.frombytes("RGB", (width, height), result.stdout).save(args.output)
    print(f"Result saved to: {args.output}")


if __name__ == "__main__":
    main()
