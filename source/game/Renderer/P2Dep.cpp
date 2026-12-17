#include "P2Dep.h"

#include "P2Resort.h" // _rx_rxRadixExchangeSort (canonical)

#include <cstdint>
#include <cstring>

// P2Dep.cpp — see P2Dep.h. Reversed from the arm64
// disassembly/DWARF of the locked target; status
// reversed, not verified. PipelineCalcNumUniqueClusters
// and the stalac allocators are reversed in P2Define.cpp,
// the radix sort in P2Resort.cpp; _rwerror/RwErrorSet are
// not reversed yet (ledger: unmapped).

int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);

// Keep _PropDownElimPath out-of-line so its static symbol
// matches the original TU; every other helper is inlined
// there and always_inline here (same pattern as
// P2Define.cpp, inverted).
#if defined(__GNUC__) && !defined(__clang__)
#define P2DEP_NOINLINE __attribute__((noinline, noclone))
#else
#define P2DEP_NOINLINE __attribute__((noinline))
#endif
#define P2DEP_INLINE __attribute__((always_inline)) inline

namespace {

// Report through _rwerror/RwErrorSet exactly as the
// original error blocks do and hand back the code, which
// becomes _rxChaseDependencies' return value.
template <typename... Args>
P2DEP_INLINE uint32 SetError(uint32 code, Args... args) {
    RwError error{0, _rwerror(static_cast<int32>(code),
                              args...)};
    RwErrorSet(&error);
    return code;
}

// p2dep.cpp:88. Linear search; null when absent (also
// when numused == 0, without touching reqentries).
P2DEP_INLINE RwReqEntry* _ReqSearch4Cluster(
    rxReq* req, RxClusterDefinition* clusterDef) {
    for (uint32 n = 0; n < req->numused; n++) {
        if (req->reqentries[n].clusterDef == clusterDef)
            return &req->reqentries[n];
    }
    return nullptr;
}

// p2dep.cpp:61. Both blocks come from the tite end; the
// req block leaks (stays allocated) when the entries
// allocation fails.
P2DEP_INLINE rxReq* _ReqCreate(RxPipelineNode* node,
                               uint32 numClusters) {
    rxReq* req =
        static_cast<rxReq*>(StalacTiteAlloc(0x20));
    if (!req)
        return nullptr;
    req->reqentries = static_cast<RwReqEntry*>(
        StalacTiteAlloc(numClusters * 0x38));
    if (!req->reqentries)
        return nullptr;
    req->numused = 0;
    req->numalloced = numClusters;
    req->node = node;
    req->unavailslots = 0;
    return req;
}

// p2dep.cpp:115. Existing entry: only a REQUIRED add
// upgrades required/originatingNode. New entry: appended
// with no numalloced check, outbf 0, assignedslot -1.
P2DEP_INLINE RwReqEntry* _ReqAddEntry(
    rxReq* req, RxClusterDefinition* clusterDef,
    RxClusterValidityReq required, uint32 inputs,
    RxPipelineNode* originatingNode) {
    RwReqEntry* reqentry =
        _ReqSearch4Cluster(req, clusterDef);
    if (reqentry) {
        if (required == rxCLREQ_REQUIRED) {
            reqentry->required = required;
            reqentry->originatingNode = originatingNode;
        }
        return reqentry;
    }
    reqentry = &req->reqentries[req->numused++];
    reqentry->clusterDef = clusterDef;
    reqentry->required = required;
    reqentry->inputs = inputs;
    reqentry->st = nullptr;
    reqentry->next = nullptr;
    reqentry->req = req;
    reqentry->outbf = 0;
    reqentry->assignedslot = 0xFFFFFFFF;
    reqentry->originatingNode = originatingNode;
    return reqentry;
}

// p2dep.cpp:159. Swap-with-last removal.
P2DEP_INLINE void _ReqDeleteEntry(rxReq* req,
                                  RwReqEntry* reqentry) {
    RwReqEntry* last =
        &req->reqentries[req->numused - 1];
    if (last != reqentry)
        *reqentry = *last;
    req->numused--;
}

// p2dep.cpp:175. Index of clusterDef in the io spec's
// clustersOfInterest, or -1 (sentinel spelling
// BELUM TERBUKTI; see header).
P2DEP_INLINE uint32 _IoSpecSearch4Cluster(
    RxIoSpec* iospec, RxClusterDefinition* clusterDef) {
    for (uint32 i = 0; i < iospec->numClustersOfInterest;
         i++) {
        if (iospec->clustersOfInterest[i].clusterDef ==
            clusterDef)
            return i;
    }
    return 0xFFFFFFFF;
}

// The presinout selection every caller makes from the
// search result: per-cluster output validity when the
// cluster is of interest, allOtherClusters otherwise.
P2DEP_INLINE RxClusterValid PresInOut(
    RxIoSpec* iospec, RxOutputSpec* outspec,
    RxClusterDefinition* clusterDef) {
    uint32 i = _IoSpecSearch4Cluster(iospec, clusterDef);
    if (i == 0xFFFFFFFF)
        return outspec->allOtherClusters;
    return outspec->outputClusters[i];
}

} // namespace

// p2dep.cpp:197. Decrement the entry's inputs; at zero
// delete it and recurse into every output that leaves
// the cluster unchanged (presinout == NOCHANGE).
P2DEP_NOINLINE static void _PropDownElimPath(
    RxPipeline* pipeline, RxPipelineNode* node,
    RxClusterDefinition* clusterDef) {
    RxIoSpec* iospec = &node->nodeDef->io;
    RwReqEntry* reqentry = _ReqSearch4Cluster(
        node->topSortData->req, clusterDef);
    if (!reqentry)
        return;
    if (--reqentry->inputs != 0)
        return;
    _ReqDeleteEntry(node->topSortData->req, reqentry);
    for (uint32 i = 0; i < node->numOutputs; i++) {
        if (node->outputs[i] == 0xFFFFFFFF)
            continue;
        RxOutputSpec* outspec = &iospec->outputs[i];
        if (PresInOut(iospec, outspec, clusterDef) ==
            rxCLVALID_NOCHANGE)
            _PropDownElimPath(
                pipeline,
                &pipeline->nodes[node->outputs[i]],
                clusterDef);
    }
}

namespace {

// p2dep.cpp:243. New scope prepended to *headref.
P2DEP_INLINE RwScopeTrace* _ScopeTraceCreate(
    RwScopeTrace** headref) {
    RwScopeTrace* scopetrace = static_cast<RwScopeTrace*>(
        StalacTiteAlloc(0x20));
    if (!scopetrace)
        return nullptr;
    scopetrace->head = nullptr;
    scopetrace->continuation = nullptr;
    scopetrace->next = *headref;
    scopetrace->parent = nullptr;
    *headref = scopetrace;
    return scopetrace;
}

// p2dep.cpp:266. Prepend entry to the scope's list.
P2DEP_INLINE void _ScopeTraceAddEntry(
    RwScopeTrace* scopetrace, RwReqEntry* reqentry) {
    reqentry->next = scopetrace->head;
    scopetrace->head = reqentry;
}

// p2dep.cpp:277. Merge q's scope tree under p's root:
// qroot becomes the last continuation of proot, its
// parent becomes proot, and it is unlinked from the
// *headref next-list (runaway if absent, as original).
P2DEP_INLINE void _ScopeTraceMerge(RwScopeTrace** headref,
                                   RwScopeTrace* p,
                                   RwScopeTrace* q) {
    RwScopeTrace* proot = p;
    while (proot->parent)
        proot = proot->parent;
    RwScopeTrace* qroot = q;
    while (qroot->parent)
        qroot = qroot->parent;
    if (proot == qroot)
        return;
    RwScopeTrace* prootfinalpage = proot;
    while (prootfinalpage->continuation)
        prootfinalpage = prootfinalpage->continuation;
    prootfinalpage->continuation = qroot;
    qroot->parent = proot;
    RwScopeTrace** pp = headref;
    while (*pp != qroot)
        pp = &(*pp)->next;
    *pp = qroot->next;
}

// p2dep.cpp:509. Backwards over the nodes: validate the
// io spec, create the req, pull downstream requirements
// up through outputs (NOCHANGE: adopt, VALID+REQUIRED:
// satisfied, INVALID+REQUIRED: error 29, INVALID+
// optional: kill the dead path), then add the node's own
// required/optional inputs. inputs is numIns throughout.
P2DEP_INLINE uint32
_PropagateDependenciesAndKillDeadPaths(
    RxPipeline* pipeline) {
    for (uint32 i = pipeline->numNodes; i-- > 0;) {
        RxPipelineNode* node = &pipeline->nodes[i];
        RxIoSpec* iospec = &node->nodeDef->io;
        for (uint32 j = 0;
             j < iospec->numClustersOfInterest; j++) {
            RxClusterDefinition* cluster =
                iospec->clustersOfInterest[j].clusterDef;
            if (!cluster)
                return SetError(31, node->nodeDef->name);
            for (uint32 k = j + 1;
                 k < iospec->numClustersOfInterest; k++) {
                if (iospec->clustersOfInterest[k]
                        .clusterDef == cluster)
                    return SetError(30, node->nodeDef->name,
                                    cluster->name);
            }
        }
        uint32 numUniqueClusters =
            PipelineCalcNumUniqueClusters(pipeline);
        rxReq* req = _ReqCreate(node, numUniqueClusters);
        node->topSortData->req = req;
        if (!req)
            return SetError(32);
        for (uint32 j = 0; j < node->numOutputs; j++) {
            if (node->outputs[j] == 0xFFFFFFFF)
                continue;
            RxPipelineNode* outnode =
                &pipeline->nodes[node->outputs[j]];
            RxOutputSpec* outspec = &iospec->outputs[j];
            rxReq* outreq = outnode->topSortData->req;
            for (uint32 k = 0; k < outreq->numused; k++) {
                RwReqEntry* entry = &outreq->reqentries[k];
                RxClusterDefinition* clusterDef =
                    entry->clusterDef;
                RxClusterValid presinout = PresInOut(
                    iospec, outspec, clusterDef);
                if (presinout == rxCLVALID_NOCHANGE) {
                    if (!_ReqAddEntry(
                            req, clusterDef,
                            entry->required,
                            node->topSortData->numIns,
                            entry->originatingNode))
                        return SetError(32);
                } else if (entry->required ==
                           rxCLREQ_REQUIRED) {
                    if (presinout != rxCLVALID_VALID)
                        return SetError(
                            29, clusterDef->name,
                            entry->originatingNode->nodeDef
                                ->name,
                            node->nodeDef->name, j,
                            outspec->name);
                } else if (presinout == rxCLVALID_INVALID) {
                    _PropDownElimPath(pipeline, outnode,
                                      clusterDef);
                }
            }
        }
        for (uint32 j = 0;
             j < iospec->numClustersOfInterest; j++) {
            RxClusterValidityReq required =
                iospec->inputRequirements[j];
            if (required == rxCLREQ_DONTWANT)
                continue;
            if (!_ReqAddEntry(
                    req,
                    iospec->clustersOfInterest[j].clusterDef,
                    required, node->topSortData->numIns,
                    node))
                return SetError(32);
        }
    }
    return 0;
}

// p2dep.cpp:661. Forwards: force-present clusters get a
// DONTWANT/inputs=1 entry; every downstream requirement
// that survives this node's outputs (presinout !=
// INVALID) sets the output bit in its driving entry's
// outbf — creating that entry (DONTWANT/1) when the
// cluster is made VALID here, only looking it up when
// it passes through unchanged.
P2DEP_INLINE uint32
_ForAllNodeReqsAddOutputClustersAndBuildContinuityBitfields(
    RxPipeline* pipeline) {
    for (uint32 i = 0; i < pipeline->numNodes; i++) {
        RxPipelineNode* node = &pipeline->nodes[i];
        RxIoSpec* iospec = &node->nodeDef->io;
        rxReq* req = node->topSortData->req;
        for (uint32 j = 0;
             j < iospec->numClustersOfInterest; j++) {
            if (!iospec->clustersOfInterest[j].forcePresent)
                continue;
            if (!_ReqAddEntry(
                    req,
                    iospec->clustersOfInterest[j].clusterDef,
                    rxCLREQ_DONTWANT, 1, node))
                return SetError(32);
        }
        for (uint32 j = 0; j < node->numOutputs; j++) {
            if (node->outputs[j] == 0xFFFFFFFF)
                continue;
            RxPipelineNode* outnode =
                &pipeline->nodes[node->outputs[j]];
            RxOutputSpec* outspec = &iospec->outputs[j];
            rxReq* outreq = outnode->topSortData->req;
            for (uint32 k = 0; k < outreq->numused; k++) {
                RwReqEntry* entry = &outreq->reqentries[k];
                RxClusterDefinition* clusterDef =
                    entry->clusterDef;
                RxClusterValid presinout = PresInOut(
                    iospec, outspec, clusterDef);
                if (presinout == rxCLVALID_INVALID)
                    continue;
                RwReqEntry* drivingreqe;
                if (presinout == rxCLVALID_NOCHANGE) {
                    drivingreqe =
                        _ReqSearch4Cluster(req, clusterDef);
                    if (!drivingreqe)
                        continue;
                } else {
                    drivingreqe = _ReqAddEntry(
                        req, clusterDef, rxCLREQ_DONTWANT,
                        1, node);
                    if (!drivingreqe)
                        return SetError(32);
                }
                drivingreqe->outbf |= 1u << (j & 31);
            }
        }
    }
    return 0;
}

// p2dep.cpp:756. Give every entry a scope, then merge
// the scopes of entries linked by a continuity bit:
// downstream required/optional entries join (or merge
// with) their driving entry's scope.
P2DEP_INLINE uint32 _TraceClusterScopes(
    RxPipeline* pipeline, RwScopeTrace** stheadref) {
    for (uint32 i = 0; i < pipeline->numNodes; i++) {
        RxPipelineNode* node = &pipeline->nodes[i];
        rxReq* req = node->topSortData->req;
        for (uint32 k = 0; k < req->numused; k++) {
            RwReqEntry* reqentry = &req->reqentries[k];
            if (reqentry->st)
                continue;
            RwScopeTrace* st =
                _ScopeTraceCreate(stheadref);
            reqentry->st = st;
            if (!st)
                return SetError(32);
            _ScopeTraceAddEntry(st, reqentry);
        }
        for (uint32 j = 0; j < node->numOutputs; j++) {
            if (node->outputs[j] == 0xFFFFFFFF)
                continue;
            RxPipelineNode* outnode =
                &pipeline->nodes[node->outputs[j]];
            rxReq* outreq = outnode->topSortData->req;
            for (uint32 k = 0; k < outreq->numused; k++) {
                RwReqEntry* reqentry =
                    &outreq->reqentries[k];
                if (reqentry->required == rxCLREQ_DONTWANT)
                    continue;
                RwReqEntry* drivingreqe =
                    _ReqSearch4Cluster(
                        req, reqentry->clusterDef);
                if (!drivingreqe ||
                    !(drivingreqe->outbf &
                      (1u << (j & 31))))
                    continue;
                if (reqentry->st) {
                    _ScopeTraceMerge(stheadref,
                                     reqentry->st,
                                     drivingreqe->st);
                } else {
                    _ScopeTraceAddEntry(drivingreqe->st,
                                        reqentry);
                    reqentry->st = drivingreqe->st;
                }
            }
        }
    }
    return 0;
}

// p2dep.cpp:852. Lowest slot not unavailable in any
// owning req wins the whole scope tree; the slot is
// then marked unavailable in every owning req.
// numslotsused quirk: max(numslotsused, assigned) + 1
// per scope (see header).
P2DEP_INLINE uint32 _AssignClusterSlots(
    RxPipeline* pipeline, RwScopeTrace** stheadref) {
    uint32 numslotsused = 0;
    for (RwScopeTrace* st = *stheadref; st; st = st->next) {
        uint32 unavailslots = 0;
        for (RwScopeTrace* st2 = st; st2;
             st2 = st2->continuation) {
            for (RwReqEntry* reqentry = st2->head;
                 reqentry; reqentry = reqentry->next)
                unavailslots |=
                    reqentry->req->unavailslots;
        }
        uint32 assignedslot = 0;
        while (unavailslots & 1) {
            unavailslots >>= 1;
            assignedslot++;
        }
        for (RwScopeTrace* st2 = st; st2;
             st2 = st2->continuation) {
            for (RwReqEntry* reqentry = st2->head;
                 reqentry; reqentry = reqentry->next) {
                reqentry->assignedslot = assignedslot;
                reqentry->req->unavailslots |=
                    1u << (assignedslot & 31);
            }
        }
        numslotsused =
            (assignedslot < numslotsused ? numslotsused
                                         : assignedslot) +
            1;
    }
    pipeline->packetNumClusterSlots = numslotsused;
    return numslotsused;
}

// p2dep.cpp:933. Distinct scope-head clusters in scope
// order; fp (when non-null) sees each with its index.
P2DEP_INLINE uint32 _EnumPipelineClusters(
    RwScopeTrace* head, EnumPipelineClustersCallBack fp,
    void* callbackprivatedata) {
    uint32 numpipelineclusters = 0;
    for (RwScopeTrace* st = head; st; st = st->next) {
        bool duplicate = false;
        for (RwScopeTrace* stdedupe = head; stdedupe != st;
             stdedupe = stdedupe->next) {
            if (stdedupe->head->clusterDef ==
                st->head->clusterDef) {
                duplicate = true;
                break;
            }
        }
        if (duplicate)
            continue;
        if (fp)
            fp(st->head->clusterDef, numpipelineclusters,
               callbackprivatedata);
        numpipelineclusters++;
    }
    return numpipelineclusters;
}

// p2dep.cpp:976. Head node's required+optional count.
P2DEP_INLINE uint32 _CountHeadNodeRqdsAndOpts(
    RxPipeline* pipeline) {
    RxPipelineNode* node = &pipeline->nodes[0];
    rxReq* req = node->topSortData->req;
    uint32 count = 0;
    for (uint32 i = 0; i < req->numused; i++) {
        RxClusterValidityReq required =
            req->reqentries[i].required;
        if (required == rxCLREQ_REQUIRED ||
            required == rxCLREQ_OPTIONAL)
            count++;
    }
    return count;
}

// p2dep.cpp:1039. One mite block per pipeline cluster;
// only the first is stored through array (contiguity of
// mite allocations makes it an array). Index unused.
P2DEP_INLINE void _MyEnumPipelineClustersCallBack(
    RxClusterDefinition* clusterdef,
    uint32 /*pipelineclusterindex*/, void* data) {
    RxPipelineCluster** array =
        static_cast<RxPipelineCluster**>(data);
    RxPipelineCluster* pipelineCluster =
        static_cast<RxPipelineCluster*>(
            StalacMiteAlloc(0x10));
    pipelineCluster->clusterRef = clusterdef;
    if (!*array)
        *array = pipelineCluster;
    pipelineCluster->creationAttributes =
        clusterdef->defaultAttributes;
}

// p2dep.cpp:1000. Head requirements into
// inputRequirements (assumed allocated when count > 0),
// then radix-sort by the first word (clusterDef
// pointer) with key range [0, 0xFFFFFFFF].
P2DEP_INLINE void
_WriteHeadNodeRqdsAndOpts2PipelineRequirements(
    RxPipeline* pipeline) {
    RxPipelineNode* node = &pipeline->nodes[0];
    rxReq* req = node->topSortData->req;
    uint32 count = 0;
    for (uint32 i = 0; i < req->numused; i++) {
        RwReqEntry* reqentry = &req->reqentries[i];
        if (reqentry->required != rxCLREQ_REQUIRED &&
            reqentry->required != rxCLREQ_OPTIONAL)
            continue;
        RxPipelineRequiresCluster* reqcl =
            &pipeline->inputRequirements[count++];
        reqcl->clusterDef = reqentry->clusterDef;
        reqcl->rqdOrOpt = reqentry->required;
        reqcl->slotIndex = reqentry->assignedslot;
    }
    pipeline->numInputRequirements = count;
    _rx_rxRadixExchangeSort(pipeline->inputRequirements,
                            count, 0x10, 0, 0, 0xFFFFFFFF);
}

// p2dep.cpp:1078. Zero the free superBlock middle, then
// mite-allocate embedded packet, pipeline clusters and
// per-node slot arrays and fill them from the assigned
// scopes; finally the head input requirements.
P2DEP_INLINE uint32 _ForAllNodesWriteClusterAllocations(
    RxPipeline* pipeline, RwScopeTrace* stHead) {
    uint32 numPipelineRequiresClusters =
        _CountHeadNodeRqdsAndOpts(pipeline);
    uint32 numPipelineClusters =
        _EnumPipelineClusters(stHead, nullptr, nullptr);
    uint8* titeBase =
        static_cast<uint8*>(StalacTiteAlloc(0));
    uint8* miteBase =
        static_cast<uint8*>(StalacMiteAlloc(0));
    std::memset(miteBase, 0,
                static_cast<uint32>(titeBase - miteBase));
    uint32 slots = pipeline->packetNumClusterSlots;
    int32 clusterSize =
        slots ? static_cast<int32>(slots * 0x30 + 0x28)
              : 0x58;
    pipeline->embeddedPacket = static_cast<RxPacket*>(
        StalacMiteAlloc(static_cast<uint32>(clusterSize)));
    pipeline->embeddedPacket->numClusters =
        static_cast<uint16>(slots);
    pipeline->embeddedPacket->pipeline = pipeline;
    pipeline->embeddedPacketState = rxPKST_PACKETLESS;
    RxPipelineCluster* pipelineClusters = nullptr;
    _EnumPipelineClusters(stHead,
                          _MyEnumPipelineClustersCallBack,
                          &pipelineClusters);
    for (uint32 i = 0; i < pipeline->numNodes; i++) {
        RxPipelineNode* node = &pipeline->nodes[i];
        if (slots)
            node->slotClusterRefs =
                static_cast<RxPipelineCluster**>(
                    StalacMiteAlloc(slots * 8));
        node->slotsContinue = static_cast<uint32*>(
            StalacMiteAlloc(slots * 8 + 8));
        uint32 numClustersOfInterest =
            node->nodeDef->io.numClustersOfInterest;
        if (numClustersOfInterest)
            node->inputToClusterSlot =
                static_cast<uint32*>(StalacMiteAlloc(
                    numClustersOfInterest * 8));
        uint32 privateDataSize =
            node->nodeDef->pipelineNodePrivateDataSize;
        if (privateDataSize)
            node->privateData = StalacMiteAlloc(
                (privateDataSize + 7) & ~7u);
        uint32 slotsContinueAND = 0xFFFFFFFF;
        rxReq* req = node->topSortData->req;
        for (uint32 j = 0; j < req->numused; j++) {
            RwReqEntry* reqentry = &req->reqentries[j];
            RxPipelineCluster* pipelineCluster = nullptr;
            for (uint32 k = 0; k < numPipelineClusters;
                 k++) {
                if (pipelineClusters[k].clusterRef ==
                    reqentry->clusterDef) {
                    pipelineCluster =
                        &pipelineClusters[k];
                    break;
                }
            }
            node->slotClusterRefs[reqentry->assignedslot] =
                pipelineCluster;
            node->slotsContinue[reqentry->assignedslot +
                                1] = reqentry->outbf;
            slotsContinueAND &= reqentry->outbf;
        }
        node->slotsContinue[0] = slotsContinueAND;
        for (uint32 j = 0; j < numClustersOfInterest;
             j++) {
            node->inputToClusterSlot[j] = 0xFFFFFFFF;
            for (uint32 k = 0; k < slots; k++) {
                if (node->slotClusterRefs[k] &&
                    node->slotClusterRefs[k]->clusterRef ==
                        node->nodeDef->io
                            .clustersOfInterest[j]
                            .clusterDef) {
                    node->inputToClusterSlot[j] = k;
                    break;
                }
            }
        }
    }
    if (numPipelineRequiresClusters)
        pipeline->inputRequirements =
            static_cast<RxPipelineRequiresCluster*>(
                StalacMiteAlloc(
                    numPipelineRequiresClusters * 0x10));
    _WriteHeadNodeRqdsAndOpts2PipelineRequirements(
        pipeline);
    return 0;
}

} // namespace

// p2dep.cpp:1245.
uint32 _rxChaseDependencies(RxPipeline* pipeline) {
    RwScopeTrace* sthead = nullptr;
    uint32 result =
        _PropagateDependenciesAndKillDeadPaths(pipeline);
    if (result)
        return result;
    result =
        _ForAllNodeReqsAddOutputClustersAndBuildContinuityBitfields(
            pipeline);
    if (result)
        return result;
    result = _TraceClusterScopes(pipeline, &sthead);
    if (result)
        return result;
    _AssignClusterSlots(pipeline, &sthead);
    return _ForAllNodesWriteClusterAllocations(pipeline,
                                                sthead);
}
