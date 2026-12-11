# License and attribution index

The upstream [LICENSE](../LICENSE) is Apache-2.0. Individual file licenses and
copyright notices retain their scopes; this index does not apply a single
license to all AEMU code.

| Component / location | Original material | Scope |
| --- | --- | --- |
| AEMU files declaring Apache-2.0 | [Root LICENSE](../LICENSE) and original file headers | Preserve each file's copyright and any applicable upstream notices. |
| `base/` files declaring MIT | [MIT terms and original notices](NOTICE.MIT) | The listed Google and ByteDance notices apply to their respective files, not to the whole repository. |
| LLVM compiler-rt files in `windows/src/` | [Apache-2.0 with LLVM exceptions](LICENSE.LLVM) and original source headers | Preserve the LLVM exception along with Apache-2.0. |
| `windows/src/getopt.c` | [Original getopt notices](NOTICE.GETOPT) | Includes Todd C. Miller's permission notice and the NetBSD Foundation's redistribution conditions. |
| NVIDIA video interface headers `dynlink_cuviddec.h`, `dynlink_nvcuvid.h` | [Original header notices](NOTICE.CUDA) | Their MIT permissions cover the named headers only. |
| CUDA interface headers `dynlink_cuda.h`, `dynlink_cuda_cuda.h` | [Original restrictions](NOTICE.CUDA), in `third-party/cuda/include/host-common/` | These headers refer to an NVIDIA EULA. Their redistribution requires the applicable agreement; the video-header MIT notice does not cover them. |

When distributing binaries, carry the applicable license texts and original
attributions with the distribution, including third-party material. The root
Apache license alone does not replace the MIT, LLVM or getopt notices.
