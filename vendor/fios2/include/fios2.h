#ifndef _FIOS2_H
#define _FIOS2_H

#include <psp2/types.h>
#include <psp2/rtc.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SCE_FIOS_OK 0

#define SCE_FIOS_TIME_NULL	   ((SceFiosTime)0)
#define SCE_FIOS_TIME_EARLIEST ((SceFiosTime)1)
#define SCE_FIOS_TIME_LATEST   ((SceFiosTime)0x7FFFFFFFFFFFFFFFLL)

#define SCE_FIOS_PRIO_MIN	  ((int8_t)-128)
#define SCE_FIOS_PRIO_DEFAULT ((int8_t)0)
#define SCE_FIOS_PRIO_MAX	  ((int8_t)127)

#define SCE_FIOS_FH_SIZE	80
#define SCE_FIOS_DH_SIZE	80
#define SCE_FIOS_OP_SIZE	168
#define SCE_FIOS_CHUNK_SIZE 64

#define SCE_FIOS_ALIGN_UP(val, align)	 (((val) + ((align)-1)) & ~((align)-1))
#define SCE_FIOS_STORAGE_SIZE(num, size) (((num) * (size)) + SCE_FIOS_ALIGN_UP(SCE_FIOS_ALIGN_UP((num), 8) / 8, 8))

#define SCE_FIOS_DH_STORAGE_SIZE(numDHs, pathMax) SCE_FIOS_STORAGE_SIZE(numDHs, SCE_FIOS_DH_SIZE + pathMax)
#define SCE_FIOS_FH_STORAGE_SIZE(numFHs, pathMax) SCE_FIOS_STORAGE_SIZE(numFHs, SCE_FIOS_FH_SIZE + pathMax)
#define SCE_FIOS_OP_STORAGE_SIZE(numOps, pathMax) SCE_FIOS_STORAGE_SIZE(numOps, SCE_FIOS_OP_SIZE + pathMax)
#define SCE_FIOS_CHUNK_STORAGE_SIZE(numChunks)	  SCE_FIOS_STORAGE_SIZE(numChunks, SCE_FIOS_CHUNK_SIZE)

#define SCE_FIOS_BUFFER_INITIALIZER \
	{ 0, 0 }
#define SCE_FIOS_PARAMS_INITIALIZER                                                                                                                                                                                                                                 \
	{                                                                                                                                                                                                                                                               \
		0, sizeof(SceFiosParams), 0, 0, 2, 1, 0, 0, 256 * 1024, 2, 0, 0, 0, 0, 0, SCE_FIOS_BUFFER_INITIALIZER, SCE_FIOS_BUFFER_INITIALIZER, SCE_FIOS_BUFFER_INITIALIZER, SCE_FIOS_BUFFER_INITIALIZER, NULL, NULL, NULL, { 66, 189, 66 }, { 0x40000, 0, 0x40000 }, { \
			8 * 1024, 16 * 1024, 8 * 1024                                                                                                                                                                                                                           \
		}                                                                                                                                                                                                                                                           \
	}
#define SCE_FIOS_OPENPARAMS_INITIALIZER \
	{ 0, 0, 0, SCE_FIOS_BUFFER_INITIALIZER }
#define SCE_FIOS_OPATTR_INITIALIZER \
	{ 0, 0, 0, 0, 0, 0, 0, 0 }
#define SCE_FIOS_RAM_CACHE_CONTEXT_INITIALIZER                           \
	{                                                                    \
		sizeof(SceFiosRamCacheContext), 0, (64 * 1024), NULL, NULL, 0, { \
			0, 0, 0                                                      \
		}                                                                \
	}

typedef enum SceFiosWhence
{
	SCE_FIOS_SEEK_SET = 0,
	SCE_FIOS_SEEK_CUR = 1,
	SCE_FIOS_SEEK_END = 2
} SceFiosWhence;

typedef enum SceFiosOpenFlags
{
	SCE_FIOS_O_RDONLY = (1 << 0),
	SCE_FIOS_O_WRONLY = (1 << 1),
	SCE_FIOS_O_RDWR = (SCE_FIOS_O_RDONLY | SCE_FIOS_O_WRONLY),
	SCE_FIOS_O_APPEND = (1 << 2),
	SCE_FIOS_O_CREAT = (1 << 3),
	SCE_FIOS_O_TRUNC = (1 << 4),
} SceFiosOpenFlags;

typedef int64_t SceFiosTime;

typedef int32_t SceFiosOp;
typedef int32_t SceFiosFH;
typedef int32_t SceFiosDH;
typedef uint64_t SceFiosDate;
typedef int64_t SceFiosOffset;
typedef int64_t SceFiosSize;

typedef struct SceFiosBuffer
{
	void *pPtr;
	size_t length;
} SceFiosBuffer;

typedef struct SceFiosOpAttr
{
	SceFiosTime deadline;
	void *pCallback;
	void *pCallbackContext;
	int32_t priority : 8;
	uint32_t opflags : 24;
	uint32_t userTag;
	void *userPtr;
	void *pReserved;
} SceFiosOpAttr;

typedef struct SceFiosRamCacheContext
{
	size_t sizeOfContext;
	size_t workBufferSize;
	size_t blockSize;
	void *pWorkBuffer;
	const char *pPath;
	intptr_t flags;
	intptr_t reserved[3];
} SceFiosRamCacheContext;

typedef struct SceFiosOpenParams
{
	uint32_t openFlags : 16;
	uint32_t opFlags : 16;
	uint32_t reserved;
	SceFiosBuffer buffer;
} SceFiosOpenParams;

typedef struct SceFiosParams
{
	uint32_t initialized : 1;
	uint32_t paramsSize : 15;
	uint32_t pathMax : 16;
	uint32_t profiling;
	uint32_t ioThreadCount;
	uint32_t threadsPerScheduler;
	uint32_t extraFlag1 : 1;
	uint32_t extraFlags : 31;
	uint32_t maxChunk;
	uint8_t maxDecompressorThreadCount;
	uint8_t reserved1;
	uint8_t reserved2;
	uint8_t reserved3;
	intptr_t reserved4;
	intptr_t reserved5;
	SceFiosBuffer opStorage;
	SceFiosBuffer fhStorage;
	SceFiosBuffer dhStorage;
	SceFiosBuffer chunkStorage;
	void *pVprintf;
	void *pMemcpy;
	void *pProfileCallback;
	int threadPriority[3];
	int threadAffinity[3];
	int threadStackSize[3];
} SceFiosParams;

typedef struct SceFiosStat
{
	SceFiosOffset st_size;
	SceFiosDate st_atime;
	SceFiosDate st_mtime;
	SceFiosDate st_ctime;
	uint32_t statFlags;
	uint32_t reserved;
	int64_t uid;
	int64_t gid;
	int64_t dev;
	int64_t ino;
	int64_t st_mode;
} SceFiosStat;

typedef struct SceFiosDirEntry
{
	SceFiosOffset fileSize;
	uint32_t statFlags;
	uint16_t nameLength;
	uint16_t fullPathLength;
	uint16_t offsetToName;
	uint16_t reserved[3];
	char fullPath[1024];
} SceFiosDirEntry;
#define SCE_FIOS_DIRENTRY_INITIALIZER { 0, 0, 0, 0, 0, {0,0,0}, "" }

typedef enum SceFiosErrorCode
{
	SCE_FIOS_ERROR_UNIMPLEMENTED = 0x80820000,
	SCE_FIOS_ERROR_CANT_ALLOCATE_OP,
	SCE_FIOS_ERROR_CANT_ALLOCATE_FH,
	SCE_FIOS_ERROR_CANT_ALLOCATE_DH,
	SCE_FIOS_ERROR_CANT_ALLOCATE_CHUNK,
	SCE_FIOS_ERROR_BAD_PATH,
	SCE_FIOS_ERROR_BAD_PTR,
	SCE_FIOS_ERROR_BAD_OFFSET,
	SCE_FIOS_ERROR_BAD_SIZE,
	SCE_FIOS_ERROR_BAD_IOVCNT,
	SCE_FIOS_ERROR_BAD_OP,
	SCE_FIOS_ERROR_BAD_FH,
	SCE_FIOS_ERROR_BAD_DH,
	SCE_FIOS_ERROR_BAD_ALIGNMENT,
	SCE_FIOS_ERROR_NOT_A_FILE,
	SCE_FIOS_ERROR_NOT_A_DIRECTORY,
	SCE_FIOS_ERROR_EOF,
	SCE_FIOS_ERROR_TIMEOUT,
	SCE_FIOS_ERROR_CANCELLED,
	SCE_FIOS_ERROR_ACCESS,
	SCE_FIOS_ERROR_DECOMPRESSION,
	SCE_FIOS_ERROR_READ_ONLY,
	SCE_FIOS_ERROR_WRITE_ONLY,
	SCE_FIOS_ERROR_MEDIA_GONE,
	SCE_FIOS_ERROR_PATH_TOO_LONG,
	SCE_FIOS_ERROR_TOO_MANY_OVERLAYS,
	SCE_FIOS_ERROR_BAD_OVERLAY,
	SCE_FIOS_ERROR_BAD_ORDER,
	SCE_FIOS_ERROR_BAD_INDEX,
	SCE_FIOS_ERROR_EVENT_NOT_HANDLED,
	SCE_FIOS_ERROR_BUSY,
	SCE_FIOS_ERROR_BAD_ARCHIVE,
	SCE_FIOS_ERROR_BAD_RESOLVE_TYPE,
	SCE_FIOS_ERROR_BAD_FLAGS,
	SCE_FIOS_ERROR_UNKNOWN,
	SCE_FIOS_ERROR_ALREADY_EXISTS
} SceFiosErrorCode;

int sceFiosInitialize(const SceFiosParams *params);
void sceFiosTerminate();

int sceFiosRenameSync(const SceFiosOpAttr *attr, const char *old_path, const char *new_path);
int sceFiosDeleteSync(const SceFiosOpAttr *attr, const char *path);

int sceFiosFHOpenSync(const SceFiosOpAttr *attr, SceFiosFH *fh, const char *path, const void *params);
SceFiosSize sceFiosFHReadSync(const SceFiosOpAttr *attr, SceFiosFH fh, void *data, SceFiosSize size);
SceFiosSize sceFiosFHPreadSync(const SceFiosOpAttr *attr, SceFiosFH fh, void *data, SceFiosSize size, SceFiosOffset offset);
SceFiosSize sceFiosFHPwriteSync(const SceFiosOpAttr *attr, SceFiosFH fh, const void *data, SceFiosSize size, SceFiosOffset offset);
SceFiosSize sceFiosFHWriteSync(const SceFiosOpAttr *attr, SceFiosFH fh, const void *data, SceFiosSize size);
int sceFiosFHCloseSync(const SceFiosOpAttr *attr, SceFiosFH fh);
int sceFiosFHSyncSync(const SceFiosOpAttr *attr, SceFiosFH fh);

SceFiosOffset sceFiosFHSeek(SceFiosFH fh, SceFiosOffset offset, SceFiosWhence whence);
SceFiosOffset sceFiosFHTell(SceFiosFH fh);
SceFiosSize sceFiosFHGetSize(SceFiosFH fh);

int sceFiosStatSync(const SceFiosOpAttr *attr, const char *path, SceFiosStat *stat);
int sceFiosChangeStatSync(const SceFiosOpAttr *attr, const char *path, SceFiosStat *stat, int bits);
int sceFiosFHStatSync(const SceFiosOpAttr *attr, SceFiosFH fh, SceFiosStat *stat);

int sceFiosFHTruncateSync(const SceFiosOpAttr *attr, SceFiosFH fh, SceFiosSize size);
int sceFiosFileTruncateSync(const SceFiosOpAttr *attr, const char *path, SceFiosSize size);

int sceFiosDirectoryCreateSync(const SceFiosOpAttr *attr, const char *path);
int sceFiosDirectoryDeleteSync(const SceFiosOpAttr *attr, const char *path);
int sceFiosDHOpenSync(const SceFiosOpAttr *attr, SceFiosDH *dh, const char *path, SceFiosBuffer buffer);
int sceFiosDHReadSync(const SceFiosOpAttr *attr, SceFiosDH dh, SceFiosDirEntry *dir);
int sceFiosDHCloseSync(const SceFiosOpAttr *attr, SceFiosDH dh);

bool sceFiosFileExistsSync(const SceFiosOpAttr *pAttr, const char *pPath);
bool sceFiosFileExists(const SceFiosOpAttr *pAttr, const char *pPath);

int sceFiosPathcmp(const char *pA, const char *pB);
int sceFiosPathncmp(const char *pA, const char *pB, size_t n);
/* CHECKME */
int sceFiosPathNormalize(const char *inPath, char *outPath, size_t outSize);

int sceFiosSyncSync(const SceFiosOpAttr *attr, const char *path, int flag);
int sceFiosDevctlSync(const SceFiosOpAttr *attr, const char *dev, unsigned int cmd, void *indata, int inlen, void *outdata, int outlen);

int sceFiosIOFilterAdd(int index, void *pFilterCallback, void *pFilterContext);
void sceFiosIOFilterCache();

SceDateTime *sceFiosDateToSceDateTime(SceFiosDate date, SceDateTime *sce_date);
SceFiosDate sceFiosDateFromSceDateTime(const SceDateTime *sce_date);

typedef enum SceFiosOverlayType {
	// src replaces dst. All accesses to dst are redirected to src.
	SCE_FIOS_OVERLAY_TYPE_OPAQUE      = 0,

	// src merges with dst. Reads check src first, then dst. Writes go to dst.
	SCE_FIOS_OVERLAY_TYPE_TRANSLUCENT = 1,

	// src merges with dst. Reads check both src and dst, and use whichever has the most recent modification time.
	// If both src and dst have the same modification time, dst is used.
	// If no file exists at src or dst, dst is used; if no file exists at dst, but a file exists at src, src is used. Writes go to dst.
	SCE_FIOS_OVERLAY_TYPE_NEWER       = 2,

	// src merges with dst. Reads check src first, then dst. Writes go to src.
	SCE_FIOS_OVERLAY_TYPE_WRITABLE    = 3
} SceFiosOverlayType;

#define SCE_FIOS_OVERLAY_ORDER_USER_FIRST 0
#define SCE_FIOS_OVERLAY_POINT_MAX 292
#define SCE_FIOS_PATH_MAX 1024

typedef int32_t SceFiosOverlayID;

typedef struct SceFiosOverlay {
    uint8_t type;
    uint8_t order;
    uint8_t reserved[10];
    SceFiosOverlayID id;
    char dst[SCE_FIOS_OVERLAY_POINT_MAX];
    char src[SCE_FIOS_OVERLAY_POINT_MAX];
} SceFiosOverlay;
#define SCE_FIOS_OVERLAY_INITIALIZER   {0,0,{0,0,0,0,0,0,0,0,0,0},0,"",""}

/** @brief A byte range inside a file.
 *        @see <c>#sceFiosResolve()</c>, <c>#sceFiosResolveSync()</c> */
typedef struct SceFiosTuple
{
	SceFiosOffset offset;                  ///< Start of the byte range
	SceFiosSize   size;                    ///< Length of the byte range, or <c>#SCE_FIOS_OFFSET_MAX</c>.
	char          path[SCE_FIOS_PATH_MAX]; ///< Full path.
} SceFiosTuple;
#define SCE_FIOS_TUPLE_INITIALIZER   { 0, 0, "" } ///< Initializes <c>#SceFiosTuple</c> to default values.



// Userland Overlay Functions
int sceFiosOverlayAdd(const SceFiosOverlay *overlay, SceFiosOverlayID *outID);
int sceFiosOverlayGetInfo(SceFiosOverlayID id, SceFiosOverlay *outOverlay);
int sceFiosOverlayGetList(SceFiosOverlayID *outList, size_t maxCount, size_t *outCount);
int sceFiosOverlayModify(SceFiosOverlayID id, const SceFiosOverlay *overlay);
int sceFiosOverlayRemove(SceFiosOverlayID id);
int sceFiosOverlayResolveSync(int resolveFlag, const char *inPath, char *outPath, SceSize maxPath);

int sceFiosOverlayAddForProcess02(SceUID pid, const SceFiosOverlay *overlay, SceFiosOverlayID *outID);
int sceFiosOverlayGetInfoForProcess02(SceUID pid, SceFiosOverlayID id, SceFiosOverlay *outOverlay);
int sceFiosOverlayGetList02(SceUID pid, SceFiosOverlayID *outList, size_t maxCount, size_t *outCount);
int sceFiosOverlayGetRecommendedScheduler02(void);
int sceFiosOverlayModifyForProcess02(SceUID pid, SceFiosOverlayID id, const SceFiosOverlay *overlay);
int sceFiosOverlayRemoveForProcess02(SceUID pid, SceFiosOverlayID id);
int sceFiosOverlayResolveSync02(SceUID pid, int resolveFlag, const char *inPath, char *outPath, SceSize maxPath);
int sceFiosOverlayResolveWithRangeSync02(SceUID pid, int resolveFlag, const char *inPath, char *outPath, SceSize maxPath, SceFiosOffset offset, SceFiosSize size);
int sceFiosOverlayThreadIsDisabled02(void);
int sceFiosOverlayThreadSetDisabled02(int disabled);

// Kernel Overlay Functions (Underlying raw external exports from vitasdk_stubs)
int _sceFiosKernelOverlayAdd(SceFiosOverlay *overlay, SceFiosOverlayID *outID);
int _sceFiosKernelOverlayAddForProcess(SceUID pid, SceFiosOverlay *overlay, SceFiosOverlayID *outID);
int _sceFiosKernelOverlayDHChstatSync(SceUID pid, SceFiosDH dh, SceFiosStat *stat, int bits);
int _sceFiosKernelOverlayDHCloseSync(SceUID pid, SceFiosDH dh);
int _sceFiosKernelOverlayDHOpenSync(SceUID pid, SceFiosDH *dh, const char *path, SceFiosBuffer buffer);
int _sceFiosKernelOverlayDHReadSync(SceUID pid, SceFiosDH dh, SceFiosDirEntry *dir);
int _sceFiosKernelOverlayDHStatSync(SceUID pid, SceFiosDH dh, SceFiosStat *stat);
int _sceFiosKernelOverlayDHSyncSync(SceUID pid, SceFiosDH dh);
int _sceFiosKernelOverlayGetInfo(SceFiosOverlayID id, SceFiosOverlay *outOverlay);
int _sceFiosKernelOverlayGetInfoForProcess(SceUID pid, SceFiosOverlayID id, SceFiosOverlay *outOverlay);
int _sceFiosKernelOverlayGetList(SceFiosOverlayID *outList, size_t maxCount, size_t *outCount);
int _sceFiosKernelOverlayGetRecommendedScheduler(int avail, const char *partially_resolved_path, SceUInt64 *a3 );
int _sceFiosKernelOverlayModify(SceFiosOverlayID id, const SceFiosOverlay *overlay);
int _sceFiosKernelOverlayModifyForProcess(SceUID pid, SceFiosOverlayID id, const SceFiosOverlay *overlay);
int _sceFiosKernelOverlayRemove(SceFiosOverlayID id);
int _sceFiosKernelOverlayRemoveForProcess(SceUID pid, SceFiosOverlayID id);
int _sceFiosKernelOverlayResolveSync(SceUID pid, int resolveFlag, const char *inPath, char *outPath, SceSize maxPath);
int _sceFiosKernelOverlayResolveWithRangeSync(SceUID pid, int resolveFlag, const char *inPath, char *outPath, SceSize maxPath, SceFiosOffset offset, SceFiosSize size);
int _sceFiosKernelOverlayThreadIsDisabled(void);
int _sceFiosKernelOverlayThreadSetDisabled(int disabled);

// Friendly wrappers to match official SDK behavior
#define sceFiosKernelOverlayAdd                       _sceFiosKernelOverlayAdd
#define sceFiosKernelOverlayAddForProcess             _sceFiosKernelOverlayAddForProcess
#define sceFiosKernelOverlayDHChstatSync              _sceFiosKernelOverlayDHChstatSync
#define sceFiosKernelOverlayDHCloseSync               _sceFiosKernelOverlayDHCloseSync
#define sceFiosKernelOverlayDHOpenSync                _sceFiosKernelOverlayDHOpenSync
#define sceFiosKernelOverlayDHReadSync                _sceFiosKernelOverlayDHReadSync
#define sceFiosKernelOverlayDHStatSync                _sceFiosKernelOverlayDHStatSync
#define sceFiosKernelOverlayDHSyncSync                _sceFiosKernelOverlayDHSyncSync
#define sceFiosKernelOverlayGetInfo                   _sceFiosKernelOverlayGetInfo
#define sceFiosKernelOverlayGetInfoForProcess         _sceFiosKernelOverlayGetInfoForProcess
#define sceFiosKernelOverlayGetList                   _sceFiosKernelOverlayGetList
#define sceFiosKernelOverlayGetRecommendedScheduler   _sceFiosKernelOverlayGetRecommendedScheduler
#define sceFiosKernelOverlayModify                    _sceFiosKernelOverlayModify
#define sceFiosKernelOverlayModifyForProcess          _sceFiosKernelOverlayModifyForProcess
#define sceFiosKernelOverlayRemove                    _sceFiosKernelOverlayRemove
#define sceFiosKernelOverlayRemoveForProcess          _sceFiosKernelOverlayRemoveForProcess
#define sceFiosKernelOverlayResolveSync               _sceFiosKernelOverlayResolveSync
#define sceFiosKernelOverlayResolveWithRangeSync      _sceFiosKernelOverlayResolveWithRangeSync
#define sceFiosKernelOverlayThreadIsDisabled          _sceFiosKernelOverlayThreadIsDisabled
#define sceFiosKernelOverlayThreadSetDisabled         _sceFiosKernelOverlayThreadSetDisabled

int sceFiosKernelOverlayAddForProcess02(SceUID pid, SceFiosOverlay *overlay, SceFiosOverlayID *outID);
int sceFiosKernelOverlayGetInfoForProcess02(SceUID pid, SceFiosOverlayID id, SceFiosOverlay *outOverlay);
int sceFiosKernelOverlayGetList02(SceUID pid, SceFiosOverlayID *outList, size_t maxCount, size_t *outCount);
int sceFiosKernelOverlayGetRecommendedScheduler02(void);
int sceFiosKernelOverlayModifyForProcess02(SceUID pid, SceFiosOverlayID id, const SceFiosOverlay *overlay);
int sceFiosKernelOverlayRemoveForProcess02(SceUID pid, SceFiosOverlayID id);
int sceFiosKernelOverlayResolveSync02(SceUID pid, int resolveFlag, const char *inPath, char *outPath, SceSize maxPath);
int sceFiosKernelOverlayResolveWithRangeSync02(SceUID pid, int resolveFlag, const char *inPath, char *outPath, SceSize maxPath, SceFiosOffset offset, SceFiosSize size);
int sceFiosKernelOverlayThreadIsDisabled02(void);
int sceFiosKernelOverlayThreadSetDisabled02(int disabled);

#ifdef __cplusplus
}
#endif

#endif
