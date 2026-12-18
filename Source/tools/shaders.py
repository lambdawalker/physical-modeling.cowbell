from pathlib import Path
with open("Shaders.h","w") as out:
    print("// Compiled shaders from bgfx/examples/01-cubes, BSD-2-Clause, see vendor/bgfx/LICENSE",file=out)
    for api in ("spirv","glsl"):
        for stage in ("vs","fs"):
            data=Path(f"vendor/bgfx/examples/runtime/shaders/{api}/{stage}_cubes.bin").read_bytes()
            print(f"static const unsigned char {api}_{stage}[]={{"+",".join(map(str,data))+"};",file=out)
