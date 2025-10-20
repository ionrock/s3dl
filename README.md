# s3dl - Simple S3 Downloader

A minimal C++ command-line tool for downloading files from AWS S3 using the AWS SDK for C++.

## Features

- Simple interface for S3 downloads
- Uses official AWS SDK for C++
- Automatic credential handling via AWS SDK
- Efficient streaming downloads

## Prerequisites

- CMake 3.10+
- C++11 compiler
- AWS SDK for C++ (built in ../aws-sdk-cpp/build/install)

## Building AWS SDK

First, build the AWS SDK for C++ (if not already built):

```bash
cd ../aws-sdk-cpp
mkdir -p build && cd build
cmake .. \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=./install \
  -DBUILD_ONLY="s3"
cmake --build . --config=Release
cmake --install . --config=Release
```

## Build s3dl

```bash
cd ../../s3dl
mkdir build && cd build
cmake ..
make
```

## Usage

Set your AWS credentials (or use AWS credentials file):
```bash
export AWS_ACCESS_KEY_ID=your_access_key
export AWS_SECRET_ACCESS_KEY=your_secret_key
```

### Download a single file:
```bash
./s3dl <bucket> <key> <output-file>
```

Example:
```bash
./s3dl my-bucket path/to/file.txt downloaded.txt
```

### Sync entire bucket (parallel download):
```bash
./s3dl <bucket> --dest <local-dir> [--threads N]
```

Examples:
```bash
# Download entire bucket with 50 threads (default)
./s3dl my-bucket --dest ./downloads

# Download with custom thread count
./s3dl my-bucket --dest ./downloads --threads 100

# Download only objects with a specific prefix
./s3dl my-bucket my-prefix/ --dest ./downloads --threads 20
```

The sync mode will:
- List all objects in the bucket (or with the specified prefix)
- Download them in parallel (default 50 threads)
- Mirror the S3 directory structure locally

## License

Public Domain
