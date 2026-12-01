#include "sensor_setup.h"
#include "updates.h"

namespace tempos {
bool withVerifiedSensorSetup(const std::filesystem::path &exe, std::string_view expectedHash,
                             const std::function<void()> &launch) {
  const auto drive = GetDriveTypeW(exe.root_path().c_str());
  return (drive == DRIVE_FIXED || drive == DRIVE_REMOVABLE) && withVerifiedExecutable(exe, expectedHash, launch);
}
bool withVerifiedExecutable(const std::filesystem::path &exe, std::string_view expectedHash,
                            const std::function<void()> &launch) {
  if (expectedHash.size() != 64 || !exe.is_absolute() || exe != exe.lexically_normal())
    return false;
  auto path = exe.root_path();

  struct Locks {
    std::vector<HANDLE> handles;
    ~Locks() { for (auto h : handles) CloseHandle(h); }
  } locks;
  // Keep each name in the verified path in place until Windows opens the image.
  for (const auto &part : exe.relative_path()) {
    path /= part;
    bool image = path == exe;
    auto h = CreateFileW(path.c_str(), image ? GENERIC_READ : FILE_READ_ATTRIBUTES,
                         image ? FILE_SHARE_READ : FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                         FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (h == INVALID_HANDLE_VALUE)
      return false;
    locks.handles.push_back(h);
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(h, &info) || (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
        bool(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == image)
      return false;
  }
  if (fileSha256(exe) != expectedHash)
    return false;
  launch();
  return true;
}
} // namespace tempos
