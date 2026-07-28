# Apply the patch on Windows

Run these commands from the root of the `life-emergence` repository.

```powershell
git status --short
git switch -c feature/patch-particles
git apply --check C:\path\to\life-emergence-patchy-particles.patch
git apply C:\path\to\life-emergence-patchy-particles.patch
cmake --build --preset windows-release
ctest --preset windows-release
.\build\windows-msvc-x64\Release\ParticleLife.exe --seed 5489
```

The patch does not change `CMakeLists.txt` or dependencies, so a new vcpkg
installation is not required. If the build directory has been removed, run
`cmake --preset windows-msvc-x64` before the build command.

After validation:

```powershell
git status
git diff --check
git add -A
git commit -m "Add local patch-particle membrane demonstrator"
git push -u origin feature/patch-particles
```
