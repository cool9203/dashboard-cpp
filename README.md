# dashboard-cpp

## build

### local

```
make
```

### 交叉編譯

#### ARM64

```
docker run --rm dockcross/linux-arm64 > ./dockcross-arm64
chmod +x ./dockcross-arm64
./dockcross-arm64 cmake -Bbuild_arm64 -H. -DCMAKE_BUILD_TYPE=Release
./dockcross-arm64 make -Cbuild_arm64
```

## run

```
./dashboard-cpp
```
