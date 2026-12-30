# Duck NVMe controller bring-up contract v1

**Maturity:** host-tested controller-register contract. This is not an operational NVMe storage driver and does not qualify any SSD or PCIe platform.

## Scope

The C11 module under \`kernel/drivers/nvme/\` implements a bounded, injectable controller bring-up sequence. The platform supplies register access, a monotonic millisecond clock, a CPU/device relax operation, and physically contiguous DMA/IOVA buffers. The module itself does not discover a PCI function, size or map a BAR, allocate DMA, enable PCI bus mastering, configure an IOMMU, or install an interrupt route.

The implementation:

1. Decodes \`CAP\` and \`VS\`, including \`MQES + 1\` without 16-bit truncation, \`DSTRD\`, \`MPSMIN/MAX\`, NVM command-set support and \`CRMS\`.
2. Uses \`CAP.TO\` for legacy controllers where \`CRMS == 0\`. For controllers advertising \`CRMS\`, it requires Controller Ready With Media support, reads \`CRTO.CRWMT\`, and does not select Controller Ready Independent of Media mode.
3. Rejects controllers advertising only the independent-of-media mode. The \`CRMS == 3\` case is handled in the with-media mode; the \`CC.CRIME\` bit remains clear.
4. Validates page-size bounds, queue depth, queue-buffer length, page alignment, DMA address width, arithmetic ranges and queue-buffer non-overlap before writing controller registers.
5. Waits for \`CSTS.RDY\` transitions using both the controller-reported timeout and a hard poll-count limit. A zero timeout field uses a 500 ms software guard; this is a defensive bound, not a claim that the controller reported 500 ms.
6. Programs \`AQA\`, \`ASQ\`, \`ACQ\`, and \`CC\` for 64-byte submission and 16-byte completion entries, then waits for ready.
7. Calculates submission/completion doorbell offsets with \`2^(2 + DSTRD)\` byte stride and validates the mapped MMIO window.

The MMIO callbacks must provide correctly ordered device-memory accesses. The platform backend is responsible for architecture-required barriers and for ensuring that 64-bit register accesses are supported by the mapping and bus.

## Explicit non-goals

This version does **not** issue Admin commands, create I/O queues, run Identify Controller/Namespace, enumerate namespaces, issue Read/Write/Flush commands, process completions, build PRP/SGL lists, support MSI/MSI-X, or mount a block device. It also does not contain a PCI-to-NVMe binding or real MMIO/DMA backend. The queue addresses are validated metadata supplied by the caller; the contract does not establish that memory is actually pinned, mapped or DMA-safe.

## Build and test

Strict C11 host contract:

~~~sh
cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
  -Ikernel/drivers/nvme \
  kernel/drivers/nvme/nvme_controller.c \
  kernel/drivers/nvme/tests/test_nvme_controller.c \
  -o build/duck-nvme-contracts
./build/duck-nvme-contracts
~~~

Sanitizer contract (GCC or Clang):

~~~sh
cc -std=c11 -O1 -g -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  -Ikernel/drivers/nvme \
  kernel/drivers/nvme/nvme_controller.c \
  kernel/drivers/nvme/tests/test_nvme_controller.c \
  -o build/duck-nvme-contracts-sanitized
./build/duck-nvme-contracts-sanitized
~~~

The same test is registered as \`dak-nvme-controller-contracts\` in the root CMake/CTest graph.

## Specification reference

The register model follows the NVM Express Base Specification, including \`CAP.TO\`, \`CAP.CRMS\`, \`CRTO.CRWMT\`, \`MQES\`, \`DSTRD\`, \`MPSMIN/MAX\`, and the controller configuration/ready handshake. The current published base specification is Revision 2.4; see the [NVM Express Base Specification page](https://nvmexpress.org/specification/nvm-express-base-specification/). This module implements only the register subset described above and is not a complete Revision 2.4 host implementation.