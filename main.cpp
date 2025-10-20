#include <aws/core/Aws.h>
#include <aws/s3/S3Client.h>
#include <aws/s3/model/GetObjectRequest.h>
#include <aws/s3/model/ListObjectsV2Request.h>
#include <fstream>
#include <iostream>
#include <vector>
#include <future>
#include <sys/stat.h>
#include <libgen.h>

void createDirectories(const std::string& path) {
    std::string dir = path;
    size_t pos = 0;
    while ((pos = dir.find('/', pos)) != std::string::npos) {
        std::string subdir = dir.substr(0, pos);
        if (!subdir.empty()) {
            mkdir(subdir.c_str(), 0755);
        }
        pos++;
    }
}

bool downloadFile(const Aws::S3::S3Client& client, const std::string& bucket,
                  const std::string& key, const std::string& output) {
    Aws::S3::Model::GetObjectRequest request;
    request.SetBucket(bucket);
    request.SetKey(key);

    auto outcome = client.GetObject(request);

    if (outcome.IsSuccess()) {
        createDirectories(output);
        auto& result = outcome.GetResult();
        std::ofstream outFile(output, std::ios::binary);
        outFile << result.GetBody().rdbuf();
        std::cout << "Downloaded s3://" << bucket << "/" << key << " -> " << output << "\n";
        return true;
    } else {
        std::cerr << "Error downloading " << key << ": " << outcome.GetError().GetMessage() << "\n";
        return false;
    }
}

int syncBucket(const std::string& bucket, const std::string& prefix,
               const std::string& destDir, int maxThreads) {
    Aws::SDKOptions options;
    Aws::InitAPI(options);

    int totalFiles = 0;
    {
        Aws::S3::S3Client s3Client;

        // List all objects
        std::vector<std::string> keys;
        Aws::S3::Model::ListObjectsV2Request listRequest;
        listRequest.SetBucket(bucket);
        if (!prefix.empty()) {
            listRequest.SetPrefix(prefix);
        }

        std::string continuationToken;
        do {
            if (!continuationToken.empty()) {
                listRequest.SetContinuationToken(continuationToken);
            }

            auto outcome = s3Client.ListObjectsV2(listRequest);
            if (!outcome.IsSuccess()) {
                std::cerr << "Error listing objects: " << outcome.GetError().GetMessage() << "\n";
                Aws::ShutdownAPI(options);
                return 1;
            }

            auto& result = outcome.GetResult();
            for (const auto& object : result.GetContents()) {
                keys.push_back(object.GetKey());
            }

            continuationToken = result.GetNextContinuationToken();
        } while (!continuationToken.empty());

        std::cout << "Found " << keys.size() << " objects. Starting download...\n";

        // Download in parallel
        std::vector<std::future<bool>> futures;
        for (const auto& key : keys) {
            std::string localPath = destDir + "/" + key;

            // Wait if we've hit max concurrent downloads
            if (futures.size() >= (size_t)maxThreads) {
                futures.front().wait();
                if (futures.front().get()) totalFiles++;
                futures.erase(futures.begin());
            }

            futures.push_back(std::async(std::launch::async, downloadFile,
                                        std::ref(s3Client), bucket, key, localPath));
        }

        // Wait for remaining downloads
        for (auto& future : futures) {
            if (future.get()) totalFiles++;
        }
    }

    Aws::ShutdownAPI(options);
    std::cout << "\nCompleted! Downloaded " << totalFiles << " files.\n";
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        std::cerr << "Usage:\n";
        std::cerr << "  Single file: " << argv[0] << " <bucket> <key> <output>\n";
        std::cerr << "  Sync bucket: " << argv[0] << " <bucket> [prefix] --dest <dir> [--threads N]\n";
        return 1;
    }

    std::string bucket = argv[1];

    // Check for sync mode (--dest flag)
    std::string destDir;
    std::string prefix;
    int maxThreads = 50;

    for (int i = 2; i < argc; i++) {
        if (std::string(argv[i]) == "--dest" && i + 1 < argc) {
            destDir = argv[++i];
        } else if (std::string(argv[i]) == "--threads" && i + 1 < argc) {
            maxThreads = std::atoi(argv[++i]);
        } else if (destDir.empty() && i == 2) {
            prefix = argv[i];
        }
    }

    // Sync mode
    if (!destDir.empty()) {
        return syncBucket(bucket, prefix, destDir, maxThreads);
    }

    // Single file mode
    if (argc < 4) {
        std::cerr << "Usage: " << argv[0] << " <bucket> <key> <output>\n";
        return 1;
    }

    std::string key = argv[2];
    std::string output = argv[3];

    Aws::SDKOptions options;
    Aws::InitAPI(options);
    {
        Aws::S3::S3Client s3Client;

        if (!downloadFile(s3Client, bucket, key, output)) {
            Aws::ShutdownAPI(options);
            return 1;
        }
    }
    Aws::ShutdownAPI(options);
    return 0;
}
