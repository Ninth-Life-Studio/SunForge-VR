#include "SunForgeRoom.h"

#if PLATFORM_ANDROID

#include "SunForgeRoomProvider.h"
#include "SunForgeXR.h"
#include "IOpenXRHMDModule.h"
#include "Misc/ScopeLock.h"
#include <android/log.h>

namespace SunForgeXR::RoomNative
{
    // UE's stock OpenXR header provides EXT_future. These optional extensions
    // use different wire layouts and entry points even on the same headset.
    // Structure IDs and field layouts checked against PICO-Unreal-Integration-SDK
    // 6.0.0, UE_5.7/Plugins/PICOOpenXR/Source/ThirdParty/PICOOpenXRLoader/include/openxr/openxr.h
    // (PICO spatial sensing rev 2 and BD rev 1, cross-checked against Khronos BD rev 3).
    using FProvider = struct FProviderHandle*;
    using FSnapshot = struct FSnapshotHandle*;
    using FEntity = uint64;
    constexpr XrStructureType Tag(int32 Id) { return static_cast<XrStructureType>(Id); }
    constexpr int32 Sensing = 1200389000;
    constexpr int32 SceneCreate = 1200392003;
    constexpr int32 MeshCreate = 1200393001;
    constexpr int32 PlaneCreate = 1010027001;
    constexpr int32 BDSensing = 1000389000;
    constexpr int32 BDSceneProvider = 1000392000;
    constexpr int32 BDPlaneProvider = 1000396000;

    enum EComponent : int32 { Location, Semantic, Rect, Polygon, Box, TriangleMesh };
    enum ELabel : int32 { FloorLabel = 1, CeilingLabel = 2, WallLabel = 3, TableLabel = 7 };
    struct FHeader { XrStructureType Type; void* Next = nullptr; };
    struct FStart { FHeader H{Tag(Sensing+24)}; FProvider Handle; };
    struct FStarted { FHeader H{Tag(Sensing+14)}; XrResult Result; };
    struct FFilter { FHeader H{Tag(Sensing+17)}; uint32 Count; int32* Labels; };
    struct FQuery { FHeader H{Tag(Sensing+18)}; FFilter* Filter; };
    struct FQueried { FHeader H{Tag(Sensing+19)}; XrResult Result; FSnapshot Snapshot; };
    struct FGet { FHeader H{Tag(Sensing+20)}; FSnapshot Snapshot; };
    struct FEntityState
    {
        FHeader H{Tag(Sensing+21)};
        FEntity Id;
        XrTime Time;
        XrUuidEXT Uuid;
    };
    template<typename T> struct FBuffer
    {
        FHeader H;
        uint32 Capacity = 0;
        uint32 Count = 0;
        T* Items = nullptr;
    };
    struct FComponentRequest { FHeader H; FEntity Id; EComponent Component; };
    // XR_PICO_spatial_mesh rev 1. Geometry only, medium detail by default.
    struct FCreateMesh { FHeader H{Tag(MeshCreate)}; uint64 Flags = 0; int32 Lod = 1; };
    struct FMeshData
    {
        FHeader H{Tag(Sensing+13)};
        uint32 VertexCapacity = 0, VertexCount = 0;
        XrVector3f* Vertices = nullptr;
        uint32 IndexCapacity = 0, IndexCount = 0;
        uint16* Indices = nullptr;
    };
    struct FLocationRequest
    {
        FHeader H;
        FEntity Id;
        EComponent Component;
        XrSpace Space;
        XrTime Time;
    };
    struct FBoxData { XrPosef Center; float Width, Height, Depth; };
    template<typename T> struct FOutput { FHeader H; T Value{}; };
    struct FCreateBD { FHeader H{Tag(BDSensing+9)}; int32 ProviderType; };
    struct FLocationBD { FHeader H{Tag(BDSensing+2)}; XrSpace BaseSpace; };

    // Reject an incompatible layout at compile time on the target ABI.
    static_assert(sizeof(FLocationRequest) == 48 && sizeof(FEntityState) == 48);
    static_assert(sizeof(FBuffer<int32>) == 32 && sizeof(FQueried) == 32);
    static_assert(sizeof(FBoxData) == 40 && sizeof(FComponentRequest) == 32);
    static_assert(sizeof(FCreateBD) == 24 && sizeof(FLocationBD) == 24);
    static_assert(sizeof(FCreateMesh) == 32 && sizeof(FMeshData) == 48);
    static_assert(sizeof(FOutput<XrSpaceLocation>) == 72);

    static void Report(const char* Operation, XrResult Result)
    {
        __android_log_print(ANDROID_LOG_INFO, "SunForgeMR", "room %s result=%d", Operation, int32(Result));
    }

    struct FApi
    {
        XrInstance Instance = XR_NULL_HANDLE;
        bool bScene = false;
        bool bPlanes = false;
        bool bMesh = false;
        bool bBD = false;

        PFN_xrPollFutureEXT Poll = nullptr;
        PFN_xrCancelFutureEXT Cancel = nullptr;
        XrResult (XRAPI_PTR *Create)(XrSession, FHeader*, FProvider*) = nullptr;
        XrResult (XRAPI_PTR *Start)(XrSession, FStart*, XrFutureEXT*) = nullptr;
        XrResult (XRAPI_PTR *CompleteStart)(XrSession, XrFutureEXT, FStarted*) = nullptr;
        XrResult (XRAPI_PTR *Query)(FProvider, FQuery*, XrFutureEXT*) = nullptr;
        XrResult (XRAPI_PTR *CompleteQuery)(FProvider, XrFutureEXT, FQueried*) = nullptr;
        XrResult (XRAPI_PTR *Get)(FProvider, FGet*, FBuffer<FEntityState>*) = nullptr;
        XrResult (XRAPI_PTR *Enumerate)(FSnapshot, FEntity, uint32, uint32*, EComponent*) = nullptr;
        XrResult (XRAPI_PTR *Read)(FSnapshot, FHeader*, FHeader*) = nullptr;
        XrResult (XRAPI_PTR *FreeSnapshot)(FSnapshot) = nullptr;
        XrResult (XRAPI_PTR *ProviderState)(FProvider, int32*) = nullptr;
        XrResult (XRAPI_PTR *Stop)(FProvider) = nullptr;
        XrResult (XRAPI_PTR *Destroy)(FProvider) = nullptr;

        // BD starts the provider directly, returns XrFutureCompletionEXT,
        // takes filter and location constraints in next, and lists by snapshot.
        XrResult (XRAPI_PTR *CreateBD)(XrSession, const FCreateBD*, FProvider*) = nullptr;
        XrResult (XRAPI_PTR *StartBD)(FProvider, const FHeader*, XrFutureEXT*) = nullptr;
        XrResult (XRAPI_PTR *CompleteStartBD)(XrSession, XrFutureEXT, XrFutureCompletionEXT*) = nullptr;
        XrResult (XRAPI_PTR *QueryBD)(FProvider, const FHeader*, XrFutureEXT*) = nullptr;
        XrResult (XRAPI_PTR *GetBD)(FSnapshot, FHeader*, FBuffer<FEntityState>*) = nullptr;
        XrResult (XRAPI_PTR *ReadBD)(FSnapshot, const FComponentRequest*, FHeader*) = nullptr;

        template<typename T> bool Bind(const char* Name, T& Target) const
        {
            PFN_xrVoidFunction Ptr = nullptr;
            XrResult Result = xrGetInstanceProcAddr(Instance, Name, &Ptr);
            if (XR_FAILED(Result) || !Ptr)
            {
                Report(Name, Result);
                return false;
            }
            Target = reinterpret_cast<T>(Ptr);
            return true;
        }

        bool InitPico()
        {
            auto& Module = IOpenXRHMDModule::Get();
            bScene = Module.IsExtensionEnabled(TEXT("XR_PICO_scene_capture"));
            bPlanes = Module.IsExtensionEnabled(TEXT("XR_PICO_spatial_plane"));
            bMesh = Module.IsExtensionEnabled(TEXT("XR_PICO_spatial_mesh"));
            return (bScene || bPlanes || bMesh) && Module.IsExtensionEnabled(TEXT("XR_PICO_spatial_sensing"))
                && Bind("xrCreateSenseDataProviderPICO", Create)
                && Bind("xrStartSenseDataProviderAsyncPICO", Start)
                && Bind("xrStartSenseDataProviderCompletePICO", CompleteStart)
                && Bind("xrQuerySenseDataAsyncPICO", Query)
                && Bind("xrQuerySenseDataCompletePICO", CompleteQuery)
                && Bind("xrGetQueriedSenseDataPICO", Get)
                && Bind("xrEnumerateSpatialEntityComponentTypesPICO", Enumerate)
                && Bind("xrGetSpatialEntityComponentDataPICO", Read)
                && Bind("xrDestroySenseDataSnapshotPICO", FreeSnapshot)
                && Bind("xrGetSenseDataProviderStatePICO", ProviderState)
                && Bind("xrStopSenseDataProviderPICO", Stop)
                && Bind("xrDestroySenseDataProviderPICO", Destroy);
        }

        bool Init(XrInstance InInstance)
        {
            Instance = InInstance;
            auto& Module = IOpenXRHMDModule::Get();
            if (!Module.IsExtensionEnabled(TEXT("XR_EXT_future"))
                || !Bind("xrPollFutureEXT", Poll) || !Bind("xrCancelFutureEXT", Cancel)) return false;
            bBD = false;
            if (InitPico()) return true;
            bMesh = false;
            bScene = Module.IsExtensionEnabled(TEXT("XR_BD_spatial_scene"));
            bPlanes = Module.IsExtensionEnabled(TEXT("XR_BD_spatial_plane"));
            bBD = (bScene || bPlanes) && Module.IsExtensionEnabled(TEXT("XR_BD_spatial_sensing"))
                && Bind("xrCreateSenseDataProviderBD", CreateBD)
                && Bind("xrStartSenseDataProviderAsyncBD", StartBD)
                && Bind("xrStartSenseDataProviderCompleteBD", CompleteStartBD)
                && Bind("xrQuerySenseDataAsyncBD", QueryBD)
                && Bind("xrQuerySenseDataCompleteBD", CompleteQuery)
                && Bind("xrGetQueriedSenseDataBD", GetBD)
                && Bind("xrEnumerateSpatialEntityComponentTypesBD", Enumerate)
                && Bind("xrGetSpatialEntityComponentDataBD", ReadBD)
                && Bind("xrDestroySenseDataSnapshotBD", FreeSnapshot)
                && Bind("xrGetSenseDataProviderStateBD", ProviderState)
                && Bind("xrStopSenseDataProviderBD", Stop)
                && Bind("xrDestroySenseDataProviderBD", Destroy);
            return bBD;
        }

        XrResult Open(XrSession Session, bool bLive, bool bUseMesh, bool bPreview, FProvider& Provider) const
        {
            if (bBD)
            {
                FCreateBD Info{};
                Info.ProviderType = bLive ? BDPlaneProvider : BDSceneProvider;
                return CreateBD(Session, &Info, &Provider);
            }
            if (bUseMesh)
            {
                FCreateMesh Info{};
                if (bPreview) Info.Lod = 2; // XR_SPATIAL_MESH_LOD_FINE_PICO
                return Create(Session, &Info.H, &Provider);
            }
            FHeader Info{Tag(bLive ? PlaneCreate : SceneCreate)};
            return Create(Session, &Info, &Provider);
        }

        XrResult Begin(XrSession Session, FProvider Provider, XrFutureEXT& Future) const
        {
            if (bBD)
            {
                const FHeader Info{Tag(BDSensing+10)};
                return StartBD(Provider, &Info, &Future);
            }
            FStart Info{};
            Info.Handle = Provider;
            return Start(Session, &Info, &Future);
        }

        XrResult FinishStart(XrSession Session, XrFutureEXT Done) const
        {
            if (bBD)
            {
                XrFutureCompletionEXT Data{XR_TYPE_FUTURE_COMPLETION_EXT};
                const XrResult Result = CompleteStartBD(Session, Done, &Data);
                return XR_FAILED(Result) ? Result : Data.futureResult;
            }
            FStarted Data{};
            const XrResult Result = CompleteStart(Session, Done, &Data);
            return XR_FAILED(Result) ? Result : Data.Result;
        }

        XrResult Ask(FProvider Provider, FFilter* Filter, XrFutureEXT& Future) const
        {
            if (bBD)
            {
                if (Filter) Filter->H.Type = Tag(BDSensing+16);
                const FHeader Info{Tag(BDSensing+13), Filter};
                return QueryBD(Provider, &Info, &Future);
            }
            FQuery Info{};
            Info.Filter = Filter;
            return Query(Provider, &Info, &Future);
        }

        XrResult List(FProvider Provider, FSnapshot Snapshot, FBuffer<FEntityState>& Entities) const
        {
            if (bBD)
            {
                FHeader Info{Tag(BDSensing+17)};
                Entities.H.Type = Tag(BDSensing+18);
                for (uint32 i = 0; i < Entities.Capacity; ++i) Entities.Items[i].H.Type = Tag(BDSensing+19);
                return GetBD(Snapshot, &Info, &Entities);
            }
            FGet Info{{Tag(Sensing+20)}, Snapshot};
            return Get(Provider, &Info, &Entities);
        }
    };

    static FApi Api;

    static bool ConvertPose(const XrPosef& Pose, FTransform& Out)
    {
        FQuat Rotation = ToFQuat(Pose.orientation);
        const FVector Position = ToFVector(Pose.position);
        if (Position.ContainsNaN() || Rotation.ContainsNaN() || Rotation.SizeSquared() < .5) return false;
        Rotation.Normalize();
        Out = FTransform(Rotation, Position);
        return true;
    }

    static bool TableTop(const FBoxData& Data, FRoomPlane& Plane)
    {
        FTransform Local;
        if (!ConvertPose(Data.Center, Local))
        {
            // Some providers supply the anchor orientation only for axis-aligned bounds.
            const FVector Offset = ToFVector(Data.Center.position);
            if (Offset.ContainsNaN()) return false;
            Local = FTransform(Offset);
        }
        const FTransform Bounds = Local * Plane.Pose;
        const double Dimensions[] = {Data.Depth, Data.Width, Data.Height};
        const FVector Axes[] = {Bounds.GetUnitAxis(EAxis::X), Bounds.GetUnitAxis(EAxis::Y), Bounds.GetUnitAxis(EAxis::Z)};
        int32 Top = 0;
        for (int32 k = 0; k < 3; ++k)
        {
            if (!FMath::IsFinite(Dimensions[k]) || Dimensions[k] <= 0 || Dimensions[k] > 100) return false;
            if (FMath::Abs(Axes[k].Z) > FMath::Abs(Axes[Top].Z)) Top = k;
        }
        // Retain the box width along local Y where possible, with +X pointing
        // down through the surface as in the opening's overhead desktop view.
        const int32 Right = Top == 1 ? 0 : 1;
        const FVector Up = Axes[Top].Z < 0 ? -Axes[Top] : Axes[Top];
        Plane.Pose = FTransform(FRotationMatrix::MakeFromXY(-Up, Axes[Right]).ToQuat(),
            Bounds.GetLocation() + Up * (Dimensions[Top] * .5));
        Plane.Size = FVector2D(Dimensions[Right], Dimensions[3 - Top - Right]);
        return true;
    }

    struct FReader
    {
        FSnapshot Snapshot;
        FEntity Id;
        XrSpace Space;
        XrTime Time;

        XrResult ReadPart(FComponentRequest& Info, FHeader& Data) const
        {
            if (!Api.bBD) return Api.Read(Snapshot, &Info.H, &Data);
            Info.H.Type = Tag(BDSensing+1);
            Data.Type = Tag(BDSensing+3+int32(Info.Component));
            return Api.ReadBD(Snapshot, &Info, &Data);
        }

        template<typename T> bool Value(EComponent Part, T& Out) const
        {
            const int32 Base = Sensing + 2 + int32(Part)*2;
            FComponentRequest Info{{Tag(Base)}, Id, Part};
            FOutput<T> Data{{Tag(Base+1)}};
            if (XR_FAILED(ReadPart(Info, Data.H))) return false;
            Out = Data.Value;
            return true;
        }

        template<typename T> bool Array(EComponent Part, TArray<T>& Out) const
        {
            const int32 Base = Sensing + 2 + int32(Part)*2;
            FComponentRequest Info{{Tag(Base)}, Id, Part};
            FBuffer<T> Data{{Tag(Base+1)}};
            if (XR_FAILED(ReadPart(Info, Data.H)) || !Data.Count || Data.Count > 4096) return false;
            Out.SetNumUninitialized(Data.Count);
            Data.Capacity = Data.Count;
            Data.Items = Out.GetData();
            if (XR_FAILED(ReadPart(Info, Data.H)) || Data.Count > Data.Capacity) return false;
            Out.SetNum(Data.Count);
            return true;
        }

        bool GetPose(FTransform& Out) const
        {
            FLocationRequest Info{{Tag(Sensing+2)}, Id, Location, Space, Time};
            FOutput<XrSpaceLocationData> Data{{Tag(Sensing+3)}};
            if (Api.bBD)
            {
                FLocationBD Base{};
                Base.BaseSpace = Space;
                const FComponentRequest RequestInfo{{Tag(BDSensing+1), &Base}, Id, Location};
                FOutput<XrSpaceLocation> PoseData{{Tag(BDSensing+3)}};
                PoseData.Value.type = XR_TYPE_SPACE_LOCATION;
                if (XR_FAILED(Api.ReadBD(Snapshot, &RequestInfo, &PoseData.H))) return false;
                Data.Value.locationFlags = PoseData.Value.locationFlags;
                Data.Value.pose = PoseData.Value.pose;
            }
            else if (XR_FAILED(Api.Read(Snapshot, &Info.H, &Data.H)))
            {
                if (!Info.Time) return false;
                Info.Time = 0; // Earlier PICO runtimes use zero to locate at the current time.
                if (XR_FAILED(Api.Read(Snapshot, &Info.H, &Data.H))) return false;
            }
            const auto Valid = XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT;
            if (Data.Value.locationFlags && (Data.Value.locationFlags & Valid) != Valid) return false;
            return ConvertPose(Data.Value.pose, Out);
        }

        XrResult GetMesh(const FTransform& Pose, uint32 Budget, TArray<FRoomTriangle>& Out) const
        {
            FComponentRequest Info{{Tag(Sensing+12)}, Id, TriangleMesh};
            FMeshData Data{};
            XrResult Result = Api.Read(Snapshot, &Info.H, &Data.H);
            if (XR_FAILED(Result)) return Result;
            if (!Data.IndexCount || !Data.VertexCount) return XR_SUCCESS;
            // The PICO component has 16-bit indices. Never allocate from an
            // unchecked count, including during the interval between reads.
            if (Data.VertexCount > 65536 || Data.IndexCount > 3 * FMath::Min(Budget, 32768u))
                return XR_ERROR_LIMIT_REACHED;
            TArray<XrVector3f> Vertices;
            TArray<uint16> Indices;
            Data.VertexCapacity = Data.VertexCount;
            Data.IndexCapacity = Data.IndexCount;
            Vertices.SetNumUninitialized(Data.VertexCapacity);
            Indices.SetNumUninitialized(Data.IndexCapacity);
            Data.Vertices = Vertices.GetData();
            Data.Indices = Indices.GetData();
            Result = Api.Read(Snapshot, &Info.H, &Data.H);
            if (XR_FAILED(Result)) return Result;
            if (Data.IndexCount > Data.IndexCapacity || Data.VertexCount > Data.VertexCapacity)
                return XR_ERROR_SIZE_INSUFFICIENT;
            if (Data.IndexCount % 3) return XR_ERROR_RUNTIME_FAILURE;

            // Vertices are local to the mesh block. Apply its tracking-space
            // pose exactly once, with no world transform or centimetre scale.
            TArray<FVector3f> Points;
            Points.Reserve(Data.VertexCount);
            for (uint32 i = 0; i < Data.VertexCount; ++i)
            {
                const FVector3f Point(Pose.TransformPosition(ToFVector(Vertices[i])));
                if (Point.ContainsNaN()) return XR_ERROR_POSE_INVALID;
                Points.Add(Point);
            }
            Out.Reserve(Data.IndexCount / 3);
            for (uint32 i = 0; i < Data.IndexCount; i += 3)
            {
                const uint16 A = Indices[i], B = Indices[i+1], C = Indices[i+2];
                if (A >= Data.VertexCount || B >= Data.VertexCount || C >= Data.VertexCount
                    || A == B || B == C || A == C) continue;
                // Restoring winding after the right-to-left handed conversion.
                Out.Add(FRoomTriangle{Points[A], Points[C], Points[B]});
            }
            if (Out.Num() < Out.Max()/2) Out.Shrink();
            return XR_SUCCESS;
        }

        bool GetPlane(FRoomPlane& Out, bool bLive) const
        {
            EComponent Parts[32]{};
            uint32 Num = 0;
            if (XR_FAILED(Api.Enumerate(Snapshot, Id, 0, &Num, nullptr)) || !Num || Num > UE_ARRAY_COUNT(Parts))
                return false;
            const uint32 Capacity = Num;
            if (XR_FAILED(Api.Enumerate(Snapshot, Id, Capacity, &Num, Parts)) || Num > Capacity) return false;
            const TArrayView<const EComponent> Components(Parts, Num);
            if (!Components.Contains(Location)) return false;
            TArray<int32> Labels;
            if (Components.Contains(Semantic) && Array(Semantic, Labels))
            {
                if (Labels.Contains(TableLabel)) Out.Kind = ERoomKind::Table;
                else if (Labels.Contains(WallLabel)) Out.Kind = ERoomKind::Wall;
                else if (Labels.Contains(CeilingLabel)) Out.Kind = ERoomKind::Ceiling;
                else if (Labels.Contains(FloorLabel)) return false;
            }
            if (!bLive && Out.Kind == ERoomKind::Other) return false;
            if (!GetPose(Out.Pose)) return false;
            if (Out.Kind == ERoomKind::Table && Components.Contains(Box))
            {
                FBoxData Bounds{};
                if (Value(Box, Bounds) && TableTop(Bounds, Out)) return true;
            }

            TArray<XrVector2f> Points;
            if (Components.Contains(Polygon) && Array(Polygon, Points) && Points.Num() >= 3)
            {
                FBox2D Bounds(ForceInit);
                for (const auto& Point : Points)
                {
                    const FVector2D P(Point.x, Point.y);
                    if (P.ContainsNaN()) return false;
                    Bounds += P;
                    Out.Boundary.Add(P);
                }
                const FVector2D Center = Bounds.GetCenter();
                for (FVector2D& Vertex : Out.Boundary) Vertex -= Center;
                Out.Pose.SetLocation(Out.Pose.TransformPosition(FVector(0, Center.X, Center.Y)));
                Out.Size = Bounds.GetSize();
            }
            else
            {
                XrRect2Df R{};
                if (!Components.Contains(Rect) || !Value(Rect, R)) return false;
                Out.Pose.SetLocation(Out.Pose.TransformPosition(FVector(0, R.offset.x, R.offset.y)));
                Out.Size = FVector2D(R.extent.width, R.extent.height);
            }
            return !Out.Size.ContainsNaN() && Out.Size.X > .01 && Out.Size.Y > .01
                && Out.Size.X < 100 && Out.Size.Y < 100 && !Out.Pose.ContainsNaN();
        }
    };

    struct FMeshCache
    {
        struct FChunk
        {
            FTransform Pose;
            XrTime Time;
            TArray<FRoomTriangle> Faces;
        };
        static constexpr int32 MaxFaces = 98304;
        using FChunks = TMap<FGuid, TSharedPtr<FChunk>>;
        FChunks Chunks;
        // During a multi-frame preview read, keep the last complete batch visible.
        // Only replaced blocks need additional face storage. All access is locked.
        FChunks Previous;
        bool bPreview = false;
        uint64 Revision = 0;
        int32 FaceCount = 0;
        int32 PreviousCount = 0;
        FSnapshot Snapshot = nullptr;
        TArray<FEntityState> Pending;
        int32 Cursor = 0;
        int32 Changed = 0;
        int32 Limited = 0;
        XrResult LastError = XR_SUCCESS;

        static FGuid Key(const FEntityState& Entity)
        {
            FGuid Guid;
            static_assert(sizeof(Guid) == sizeof(Entity.Uuid.data));
            FMemory::Memcpy(&Guid, Entity.Uuid.data, sizeof(Guid));
            return Guid;
        }

        void Finish()
        {
            if (Snapshot) Api.FreeSnapshot(Snapshot);
            Snapshot = nullptr;
            Pending.Empty();
            Previous.Empty();
            PreviousCount = 0;
        }

        void Clear()
        {
            if (FaceCount || PreviousCount) ++Revision;
            Finish();
            Chunks.Empty();
            FaceCount = 0;
        }

        void Begin(FSnapshot InSnapshot, TArray<FEntityState>&& Entities, bool bInPreview)
        {
            bPreview = bInPreview;
            if (bPreview)
            {
                Previous = Chunks;
                PreviousCount = FaceCount;
            }
            Snapshot = InSnapshot;
            Pending = MoveTemp(Entities);
            Cursor = Changed = Limited = 0;
            LastError = XR_SUCCESS;
            // PICO returns full membership. Disappearance of a UUID means
            // removal, even if the new snapshot has no blocks at all.
            TSet<FGuid> Present;
            Present.Reserve(Pending.Num());
            for (const FEntityState& Entity : Pending)
                if (Entity.Id) Present.Add(Key(Entity));
            for (auto It = Chunks.CreateIterator(); It; ++It)
            {
                if (Present.Contains(It.Key())) continue;
                FaceCount -= It.Value()->Faces.Num();
                It.RemoveCurrent();
                ++Changed;
            }
        }

        void Update(const FEntityState& Entity, XrSpace Space)
        {
            if (!Entity.Id) return;
            const FGuid Guid = Key(Entity);
            const auto* Entry = Chunks.Find(Guid);
            FChunk* Old = Entry ? Entry->Get() : nullptr;
            FReader Reader{Snapshot, Entity.Id, Space, 0};
            FTransform Pose;
            const bool bLocated = Reader.GetPose(Pose);
            // Re-locate even stable geometry after a recenter within a space.
            if (Old && bLocated && Entity.Time && Old->Time == Entity.Time
                && Old->Pose.Equals(Pose, .0001)) return;
            const int32 OldCount = Old ? Old->Faces.Num() : 0;
            TArray<FRoomTriangle> Faces;
            const XrResult Result = bLocated
                ? Reader.GetMesh(Pose, MaxFaces - FaceCount + OldCount, Faces)
                : XR_ERROR_POSE_INVALID;
            if (XR_FAILED(Result))
            {
                LastError = Result;
                if (Result == XR_ERROR_LIMIT_REACHED) ++Limited;
                // A transient read error is not a removal. Retry this block on
                // the next complete membership list without blinking it out.
                if (bPreview) return;
                Faces.Reset();
            }
            if (Faces.IsEmpty())
            {
                if (Old)
                {
                    FaceCount -= OldCount;
                    Chunks.Remove(Guid);
                    ++Changed;
                }
                return;
            }
            // Some runtimes bump the update time even with identical vertices.
            if (bPreview && Old && OldCount == Faces.Num()
                && FMemory::Memcmp(Old->Faces.GetData(), Faces.GetData(), Faces.Num() * sizeof(FRoomTriangle)) == 0)
            {
                Old->Time = Entity.Time;
                Old->Pose = Pose;
                return;
            }
            FaceCount += Faces.Num() - OldCount;
            Chunks.Add(Guid, MakeShared<FChunk>(FChunk{Pose, Entity.Time, MoveTemp(Faces)}));
            ++Changed;
        }

        bool Advance(XrSpace Space)
        {
            // Limit native reads per game frame. There is at most one retained
            // snapshot, owned until this pass completes or the request stops.
            const double Until = FPlatformTime::Seconds() + .001;
            const int32 End = FMath::Min(Cursor + 32, Pending.Num());
            while (Cursor < End)
            {
                Update(Pending[Cursor++], Space);
                if (FPlatformTime::Seconds() >= Until) break;
            }
            if (Cursor < Pending.Num()) return false;
            if (Changed) ++Revision;
            __android_log_print(ANDROID_LOG_INFO, "SunForgeMR",
                "mesh result=%d entities=%d blocks=%d changed=%d triangles=%d preview=%d limited=%d",
                int32(LastError), Pending.Num(), Chunks.Num(), Changed, FaceCount, int32(bPreview), Limited);
            Finish();
            return true;
        }

        TArray<FRoomTriangle> Copy() const
        {
            TArray<FRoomTriangle> Output;
            const bool bReading = bPreview && Snapshot;
            Output.Reserve(bReading ? PreviousCount : FaceCount);
            for (const auto& Pair : (bReading ? Previous : Chunks)) Output.Append(Pair.Value->Faces);
            return Output;
        }
    };

    struct FReaderState
    {
        enum class EPhase { Idle, Starting, Ready, Querying, ReadingMesh, Finished };
        EPhase Phase = EPhase::Idle;
        FProvider Provider = nullptr;
        XrFutureEXT Future = XR_NULL_FUTURE_EXT;
        XrSpace LastSpace = XR_NULL_HANDLE;
        double NextPoll = 0;
        double Deadline = 0;
        bool bLive = false;
        bool bUseMesh = false;
        bool bPlanesOnly = false;
        bool bMeshPreview = false;
        bool bRunning = false;
        double EarliestLiveRead = 0.;
        double LastValid = 0.;
        TArray<FRoomPlane> Planes;
        FMeshCache Mesh;

        void Release()
        {
            Mesh.Clear();
            if (Future != XR_NULL_FUTURE_EXT)
            {
                XrFutureCancelInfoEXT Info{XR_TYPE_FUTURE_CANCEL_INFO_EXT};
                Info.future = Future;
                Report("cancel", Api.Cancel(Api.Instance, &Info));
                Future = XR_NULL_FUTURE_EXT;
            }
            if (Provider)
            {
                // Cancellation can race a completed start. Resolve actual state
                // before release so Stop is paired with an acquired provider.
                int32 Actual = 0;
                if (XR_SUCCEEDED(Api.ProviderState(Provider, &Actual))) bRunning = Actual == 1;
                if (bRunning) Report("stop", Api.Stop(Provider));
                Report("destroy", Api.Destroy(Provider));
                Provider = nullptr;
            }
            bRunning = false;
        }

        void Reset()
        {
            Release();
            Phase = EPhase::Idle;
            NextPoll = 0;
            bLive = bMeshPreview || bPlanesOnly || !Api.bScene;
            bUseMesh = bLive && Api.bMesh && !bPlanesOnly;
            LastSpace = XR_NULL_HANDLE;
            EarliestLiveRead = LastValid = 0.;
            Planes.Reset();
        }

        void Fallback(XrResult Failure)
        {
            Release();
            if (bMeshPreview)
            {
                // A stalled provider may need recreation. Never redirect
                // preview to saved scenes or planes, or retry permission errors.
                const bool bRetry = Failure == XR_ERROR_RUNTIME_FAILURE || Failure == XR_TIMEOUT_EXPIRED
                    || Failure == XR_ERROR_SESSION_NOT_READY || Failure == XR_ERROR_SESSION_NOT_RUNNING
                    || Failure == XR_ERROR_TIME_INVALID || Failure == XR_ERROR_POSE_INVALID
                    || Failure == XR_ERROR_FUTURE_INVALID_EXT || Failure == XR_ERROR_HANDLE_INVALID
                    || Failure == XR_ERROR_LIMIT_REACHED || Failure == XR_ERROR_SIZE_INSUFFICIENT
                    || Failure == XR_SUCCESS; // Successful call without an output handle.
                Phase = bRetry ? EPhase::Idle : EPhase::Finished;
                NextPoll = FPlatformTime::Seconds() + 1.;
                Report(bRetry ? "mesh-preview-restart" : "mesh-preview-stop", Failure);
                return;
            }
            const bool NextMesh = !bLive && Api.bMesh;
            // With spatial mesh the second reader already owns the live planes.
            const bool Switch = NextMesh || (!bLive && Api.bPlanes);
            Phase = Switch ? EPhase::Idle : EPhase::Finished;
            Planes.Reset();
            EarliestLiveRead = LastValid = NextPoll = 0.;
            bUseMesh = NextMesh;
            bLive |= Switch;
        }

        XrResult Collect(FSnapshot Snapshot, XrSpace Space, XrTime Time)
        {
            FBuffer<FEntityState> Entities{{Tag(Sensing+22)}};
            XrResult Result = Api.List(Provider, Snapshot, Entities);
            if (XR_FAILED(Result)) return Result;
            if (Entities.Count > (bUseMesh ? 4096u : 1024u)) return XR_ERROR_LIMIT_REACHED;
            TArray<FEntityState> States;
            if (Entities.Count)
            {
                States.SetNum(Entities.Count);
                Entities.Capacity = Entities.Count;
                Entities.Items = States.GetData();
                Result = Api.List(Provider, Snapshot, Entities);
                if (XR_FAILED(Result)) return Result;
                if (Entities.Count > Entities.Capacity) return XR_ERROR_SIZE_INSUFFICIENT;
            }

            if (bUseMesh)
            {
                States.SetNum(Entities.Count);
                Mesh.Begin(Snapshot, MoveTemp(States), bMeshPreview);
                Phase = EPhase::ReadingMesh;
                NextPoll = 0.;
                return XR_SUCCESS;
            }

            TArray<FRoomPlane> NewPlanes;
            int32 Counts[4]{};
            for (uint32 i = 0; i < Entities.Count; ++i)
            {
                FReader Reader{Snapshot, States[i].Id, Space, Time};
                FRoomPlane Plane;
                if (!Reader.GetPlane(Plane, bLive)) continue;
                ++Counts[int32(Plane.Kind)];
                NewPlanes.Add(MoveTemp(Plane));
            }
            __android_log_print(ANDROID_LOG_INFO, "SunForgeMR",
                "room live=%d result=%d entities=%u wall=%d ceiling=%d table=%d other=%d",
                int32(bLive), int32(Result), Entities.Count, Counts[0], Counts[1], Counts[2], Counts[3]);
            if (!NewPlanes.IsEmpty() || !bLive || FPlatformTime::Seconds() > LastValid + 2.)
            {
                Planes = MoveTemp(NewPlanes);
                if (!Planes.IsEmpty()) LastValid = FPlatformTime::Seconds();
            }
            return Result;
        }

        void QueryFailed(double Now, XrResult Result)
        {
            // The Ultra may return XR_ERROR_RUNTIME_FAILURE while the real-time
            // detector is still gathering its first frames. Keep the provider
            // alive until the opening takes its snapshot. Never retry a denied request.
            if (bLive && (Result == XR_ERROR_RUNTIME_FAILURE || Result == XR_TIMEOUT_EXPIRED))
            {
                Phase = EPhase::Ready;
                EarliestLiveRead = Now + .45;
                NextPoll = Now + (bUseMesh ? .55 : 1.);
                if (Now > LastValid + 2.) Planes.Reset();
                return;
            }
            Fallback(Result);
        }

        void Step(XrSession Session, XrTime Time, XrSpace Space)
        {
            if (LastSpace && LastSpace != Space) Reset();
            LastSpace = Space;
            const double Now = FPlatformTime::Seconds();
            if (Now < NextPoll || Phase == EPhase::Finished) return;
            // Stored room data is safe to request during the movie, but the
            // Ultra needs active passthrough before it produces depth updates.
            // Start the live timeout only once the player can see the room.
            if (bLive && Phase == EPhase::Idle && Status() != EStatus::Presenting) return;
            if (Phase == EPhase::ReadingMesh)
            {
                if (!Mesh.Advance(Space)) return;
                if (Mesh.FaceCount) LastValid = Now;
                Phase = EPhase::Ready;
                EarliestLiveRead = Now + (bMeshPreview ? .10 : .35);
                NextPoll = Now + (bMeshPreview ? .30 : .7);
                return;
            }
            if (!bMeshPreview && bUseMesh && bRunning && Now > LastValid + 9.)
            {
                if (Api.bPlanes)
                {
                    Report("mesh-no-data", XR_TIMEOUT_EXPIRED);
                    Fallback(XR_TIMEOUT_EXPIRED);
                    return;
                }
                Mesh.Clear();
            }
            NextPoll = Now + .02;
            if (Phase == EPhase::Idle)
            {
                XrResult Result = Api.Open(Session, bLive, bUseMesh, bMeshPreview, Provider);
                Report(bMeshPreview ? "create-mesh-fine" : bUseMesh ? "create-mesh" : bLive ? "create-plane" : "create-scene", Result);
                if (XR_FAILED(Result) || !Provider) { Fallback(Result); return; }
                Result = Api.Begin(Session, Provider, Future);
                Report("start", Result);
                if (XR_FAILED(Result) || !Future) { Fallback(Result); return; }
                Phase = EPhase::Starting;
                Deadline = Now + 5;
                return;
            }
            if (Phase == EPhase::Ready)
            {
                int32 Labels[] = {CeilingLabel, WallLabel, TableLabel};
                FFilter Filter{};
                Filter.Count = UE_ARRAY_COUNT(Labels);
                Filter.Labels = Labels;
                XrResult Result = Api.Ask(Provider, bLive ? nullptr : &Filter, Future);
                if (XR_FAILED(Result) || !Future) { Report("query", Result); QueryFailed(Now,Result); return; }
                Phase = EPhase::Querying;
                Deadline = Now + (bUseMesh ? 8. : 5.);
                return;
            }

            XrFuturePollInfoEXT Info{XR_TYPE_FUTURE_POLL_INFO_EXT};
            Info.future = Future;
            XrFuturePollResultEXT Poll{XR_TYPE_FUTURE_POLL_RESULT_EXT};
            XrResult Result = Api.Poll(Api.Instance, &Info, &Poll);
            if (XR_FAILED(Result)) { Report("poll", Result); Fallback(Result); return; }
            if (Poll.state != XR_FUTURE_STATE_READY_EXT)
            {
                if (Now > Deadline) { Report("timeout", XR_TIMEOUT_EXPIRED); Fallback(XR_TIMEOUT_EXPIRED); }
                return;
            }
            const XrFutureEXT Done = Future;
            Future = XR_NULL_FUTURE_EXT;
            if (Phase == EPhase::Starting)
            {
                Result = Api.FinishStart(Session, Done);
                Report("started", Result);
                if (XR_FAILED(Result)) { Fallback(Result); return; }
                bRunning = true;
                Phase = EPhase::Ready;
                if (bLive)
                {
                    if (bUseMesh) LastValid = Now;
                    EarliestLiveRead = Now + .35;
                    // An update event can move this forward. Give the first
                    // mesh time to arrive before issuing a speculative query.
                    NextPoll = Now + (bUseMesh ? 2.4 : 1.6);
                }
                return;
            }

            FQueried Data{};
            if (Api.bBD) Data.H.Type = Tag(BDSensing+14);
            Result = Api.CompleteQuery(Provider, Done, &Data);
            if (XR_SUCCEEDED(Result)) Result = Data.Result;
            if (XR_SUCCEEDED(Result) && Data.Snapshot)
                Result = Collect(Data.Snapshot, Space, Time);
            if (Phase == EPhase::ReadingMesh) return; // ownership moved to Mesh
            if (!Data.Snapshot)
            {
                if (!bLive || Now > LastValid + 2.) Planes.Reset();
                Report("empty-snapshot", Result);
            }
            if (Data.Snapshot) Api.FreeSnapshot(Data.Snapshot);
            if (XR_FAILED(Result)) { Report("read", Result); QueryFailed(Now,Result); return; }
            if (!bLive && Planes.IsEmpty()) { Fallback(Result); return; }
            // Never launch Room Capture. Poll live planes while the app asks for
            // them, or refresh the existing room infrequently to follow recentering.
            Phase = EPhase::Ready;
            EarliestLiveRead = Now + .45;
            NextPoll = Now + (bUseMesh ? .7 : bLive ? 1.15 : 3.0);
        }
    };

    static FReaderState State;
    static FReaderState LivePlanes;
    static bool bReadBoth = false;
    static void ResetReaders(bool bMeshPreview = false)
    {
        State.bMeshPreview = bMeshPreview;
        State.Reset();
        LivePlanes.bPlanesOnly = true;
        LivePlanes.Reset();
        bReadBoth = false;
    }
    static FCriticalSection Mutex;
    static bool bAvailable = false;
    static bool bRequested = false;
}

namespace SunForgeXR
{
    void RoomInitialize(XrInstance Instance)
    {
        using namespace RoomNative;
        FScopeLock Lock(&Mutex);
        bAvailable = Api.Init(Instance);
        __android_log_print(ANDROID_LOG_INFO, "SunForgeMR", "room available=%d scene=%d plane=%d bd=%d mesh=%d",
            int32(bAvailable), int32(Api.bScene), int32(Api.bPlanes), int32(Api.bBD), int32(Api.bMesh));
    }

    void RoomEvent(const XrEventDataBaseHeader* Event)
    {
        using namespace RoomNative;
        if (Event->type != Tag(Sensing+23) && Event->type != Tag(BDSensing+12)) return;
        FScopeLock Lock(&Mutex);
        if (!bRequested) return;
        // The updated event has the same header + provider field in both families.
        struct FUpdated { FHeader H; FProvider Provider; };
        const FProvider Provider = reinterpret_cast<const FUpdated*>(Event)->Provider;
        for (FReaderState* Reader : {&State,&LivePlanes})
            if (Reader->bLive && Reader->Provider == Provider && Reader->Phase == FReaderState::EPhase::Ready)
                Reader->NextPoll = Reader->EarliestLiveRead;
    }

    void RoomShutdown()
    {
        using namespace RoomNative;
        FScopeLock Lock(&Mutex);
        bRequested = false;
        ResetReaders();
    }

    void RequestRoom(bool bEnabled)
    {
        using namespace RoomNative;
        FScopeLock Lock(&Mutex);
        if (bEnabled == bRequested && !State.bMeshPreview) return;
        ResetReaders();
        bRequested = bEnabled && bAvailable;
    }

    void RequestMeshPreview(bool bEnabled)
    {
        using namespace RoomNative;
        FScopeLock Lock(&Mutex);
        if (bEnabled == (bRequested && State.bMeshPreview)) return;
        const bool bCanPreview = bAvailable && Api.bMesh && !Api.bBD;
        ResetReaders(bEnabled && bCanPreview);
        bRequested = bEnabled && bCanPreview;
        if (bEnabled && !bCanPreview) Report("mesh-preview-unavailable", XR_ERROR_FEATURE_UNSUPPORTED);
    }

    bool SupportsRoom()
    {
        FScopeLock Lock(&RoomNative::Mutex);
        return RoomNative::bAvailable;
    }

    TArray<FRoomPlane> RoomPlanes()
    {
        FScopeLock Lock(&RoomNative::Mutex);
        return RoomNative::bReadBoth ? RoomNative::LivePlanes.Planes : RoomNative::State.Planes;
    }

    uint64 MeshRevision()
    {
        FScopeLock Lock(&RoomNative::Mutex);
        return RoomNative::State.Mesh.Revision;
    }

    TArray<FRoomTriangle> RoomTriangles()
    {
        FScopeLock Lock(&RoomNative::Mutex);
        return RoomNative::State.Mesh.Copy();
    }

    void RoomUpdate(XrSession Session, XrTime DisplayTime, XrSpace TrackingSpace)
    {
        using namespace RoomNative;
        FScopeLock Lock(&Mutex);
        if (bRequested && Session && TrackingSpace && DisplayTime > 0)
        {
            State.Step(Session, DisplayTime, TrackingSpace);
            // Retain the independently tracked table even while the mesh is
            // warming up. Both providers use the same PICO spatial API.
            if (!State.bMeshPreview && Api.bPlanes && Api.bMesh && State.bLive)
                bReadBoth = true;
            if (bReadBoth) LivePlanes.Step(Session,DisplayTime,TrackingSpace);
        }
    }
}

#endif // PLATFORM_ANDROID
