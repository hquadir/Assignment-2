# Experiments with Meltdown and Spectre Attacks

**Course:** Computer Architecture  
**Experiment dates:** December 7–8, 2026

## Abstract

This experiment investigates Meltdown and Spectre, two transient-execution vulnerabilities related to the microarchitectural behavior of modern processors. An Ubuntu Linux host and an isolated QEMU/KVM virtual machine were used to examine vulnerability and mitigation status, run the course demonstration programs, and measure the latency of memory accesses for different working-set sizes. The Meltdown repository's basic self-test returned the expected sample string. The Spectre demonstration compiled but terminated with an illegal-instruction error. Follow-up diagnostics showed that the executable contains RDTSCP timing instructions that the physical processor advertises but the virtual CPU does not, providing strong evidence of an instruction-compatibility problem. A supporting cache experiment produced median latencies of 1.14 ns/access for a 16 KiB working set and 74.65 ns/access for a 64 MiB working set. These results illustrate the importance of processor architecture, virtualization, operating-system protections, and cache behavior when evaluating transient-execution vulnerabilities. Neither experiment established successful disclosure of protected memory.

## 1. How Meltdown and Spectre work

### 1.1 Background

Modern processors use out-of-order execution, branch prediction, and speculative execution to improve instruction throughput. When speculative work is discarded, architectural state is corrected, but some microarchitectural effects may remain. For example, cache state can affect the time required by subsequent memory accesses. Such timing differences can expose information that is not directly visible through the architectural interface. Meltdown and Spectre exploit different aspects of this distinction [1, 2].

### 1.2 Meltdown

Meltdown (CVE-2017-5754) concerns the enforcement of memory privilege boundaries during transient execution. On affected processors, the microarchitectural consequences of an unauthorized access can become observable even though the access is not permitted to retire architecturally. This can undermine the isolation between user-space programs and kernel memory [1]. The classic vulnerability is processor-dependent: not every x86 processor is affected. The AMD processor used in this experiment was reported as `Not affected` by the Linux kernel.

### 1.3 Spectre

Spectre is a family of vulnerabilities associated with incorrect speculative control flow. Spectre variant 1 (CVE-2017-5753) is commonly associated with speculative bounds-check bypass; variant 2 (CVE-2017-5715) is associated with indirect branch prediction. Although incorrect speculation is eventually discarded, its microarchitectural effects can remain measurable [2, 3].

Unlike classic Meltdown, Spectre does not necessarily depend on a failure of the processor's privilege-check enforcement. It instead exploits the gap between the architectural behavior of a program and the microarchitectural behavior of speculative execution.

| Characteristic | Meltdown | Spectre |
|---|---|---|
| Primary issue | Transient behavior around privilege enforcement | Incorrect speculative control flow |
| Security boundary | In classic Meltdown, user/kernel isolation | Software isolation and data-access boundaries |
| Observable effect | Microarchitectural side channel | Microarchitectural side channel |
| Principal mitigations | Page-table isolation and hardware changes | Speculation barriers, bounds-check hardening, branch-prediction controls and hardware changes |

## 2. Experimental environment and setup

### 2.1 Host system

| Parameter | Observed value |
|---|---|
| Processor | AMD FX-8310 Eight-Core Processor |
| Architecture | x86_64 |
| Logical CPUs | 8 |
| Operating system | Ubuntu 22.04.5 LTS (Jammy Jellyfish) |
| Kernel | 6.8.0-149-generic |
| RAM | Approximately 24 GB (23 GiB reported) |
| L1 data cache | 128 KiB total, 8 instances |
| L2 cache | 8 MiB total, 4 instances |
| L3 cache | 8 MiB |
| Hardware virtualization | AMD-V, KVM |
| GCC | 11.4.0 |
| Git | 2.34.1 |
| Initial available root storage | 2.5 GiB |
| Available home partition storage | 155 GiB |

The initial host configuration and vulnerability reports are recorded in [system_information.txt](evidence/system_information.txt).

### 2.2 Virtual machine

| Parameter | Observed/configured value |
|---|---|
| Hypervisor | QEMU 6.2.0 with KVM acceleration |
| Guest CPU model | QEMU Virtual CPU version 2.5+ |
| Guest operating system | Ubuntu Server 22.04.5 LTS |
| Guest kernel (observed during diagnostics) | 5.15.0-119-generic |
| Virtual CPUs | 2 |
| Guest RAM | 4 GiB |
| Virtual disk | 20 GiB dynamically allocated QCOW2 image |
| GCC | 11.4.0 |
| GNU Make | 4.3 |
| Git | 2.34.1 |
| Network | Disabled for the isolated experimental configuration; temporarily enabled for package and repository downloads |

The virtual disk was created in the home partition to avoid exhausting the root partition. The Ubuntu installation ISO was downloaded from the official Ubuntu release server and its SHA-256 checksum verification returned `OK`. The guest kernel was older than the host kernel but was still a security-patched kernel. A historically vulnerable kernel and compatible physical CPU were not established; this limits the scope of the experiments.

QEMU configuration details are available in [qemu_information.txt](evidence/qemu_information.txt).

![Guest operating system and vulnerability diagnostics](evidence/vm_diagnosis.png)

### 2.3 Problems encountered and troubleshooting

| Problem | Troubleshooting action | Outcome |
|---|---|---|
| The host root partition had limited available storage. | Identified the separate home partition and placed the VM disk and ISO there. | 155 GiB of home storage was available before creating the VM. |
| QEMU was not installed. | Checked virtualization support and simulated package installation before installing QEMU. | QEMU and its disk utility were installed. |
| QEMU installation returned HTTP 404 errors for the package revision ending in `6.31`. | Refreshed the APT package index and retried the installation. | The newer revision ending in `6.32` installed successfully. |
| The fresh guest lacked GCC and Make. | Installed the required development tools after establishing temporary guest networking. | GCC, Make and Git version checks succeeded. |
| The guest could not resolve Ubuntu repository addresses. | Inspected the guest network interface, routing and DNS configuration; configured DHCP on the guest interface. | Repository access was restored and package installation succeeded. |
| Spectre compilation initially failed due to a mistyped optimization option. | Corrected the zero in the option to the letter O. | Compilation succeeded. |
| Spectre terminated with an illegal-instruction error. | Examined the executable format, guest and host CPU feature flags, kernel diagnostic log and static disassembly. | The log reported `trap invalid opcode`; RDTSCP is present in the executable and advertised by all eight host logical CPUs but absent from the guest CPU flags. This is a strongly supported likely cause. Successful execution was not established. |
| Classic Meltdown was reported as not affecting the processor. | Compared vulnerability status in the host and guest. | Both reported `Not affected`. This hardware limitation remained. |

![Missing development tools in the initial guest](evidence/vm_compiler_status.png)

![Development tools installed successfully](evidence/vm_tools_installed.png)

## 3. Experimental results

### 3.1 Vulnerability diagnostics

Linux exposes its reported vulnerability and mitigation status through sysfs [3]. The following results were collected before interpreting the demonstration outcomes.

| Vulnerability | Host status | Guest status |
|---|---|---|
| Meltdown | Not affected | Not affected |
| Spectre variant 1 | Mitigation active | Mitigation active |
| Spectre variant 2 | Mitigation active | Mitigation active |

For Spectre variant 1, the host reported usercopy/swapgs barriers and user-pointer sanitization. For variant 2, it reported retpolines, conditional IBPB, disabled STIBP and RSB filling, among other status details. The guest reported the same variant 1 mitigation; its variant 2 status included retpolines, disabled STIBP and RSB filling, with PBRSB-eIBRS and BHI reported as not affected. The complete host output is in the system information evidence file. A kernel-reported mitigation is not a universal guarantee against every attack variant, and the status output does not independently demonstrate an exploit.

### 3.2 Meltdown demonstration

The course-provided Meltdown demonstration repository was used for its basic self-test. The test was compiled and run within the Linux guest using the repository's own sample data.

Observed output:

```text
Expect: Wait, do you smell something burning?
Got:    Wait, do you smell something burning?
```

![Meltdown basic self-test: matching expected and returned sample text](evidence/meltdown_result.png)

The expected and returned strings matched. Therefore, the basic self-test was successful. However, it used accessible sample data; it did not establish unauthorized access to kernel or other protected memory. The host and guest both reported that classic Meltdown did not affect the CPU. No protected-memory disclosure was demonstrated.

### 3.3 Spectre demonstration

The course-provided Spectre demonstration was compiled after limiting its sample-text experiment to 34 bytes. Compilation succeeded following correction of the compiler-option typo. The executable started but terminated before producing a successful sample-text recovery.

Observed output:

```text
Reading 34 bytes:
timeout: the monitored command dumped core
Illegal instruction
```

The subsequent kernel diagnostic output included `trap invalid opcode`. The VM exposed a generic QEMU virtual CPU rather than the full physical processor model. An unavailable or invalid instruction is consistent with this failure. Follow-up diagnostics, described below, identified a likely CPU feature incompatibility. The kernel log records a processor exception rather than evidence that a Spectre mitigation blocked the demonstration. The active kernel mitigations are a separate observation; they were not demonstrated to be the cause of the crash.

**Outcome:** Compilation succeeded, execution was attempted, but the Spectre demonstration failed at runtime. No successful Spectre data recovery was established.

![Spectre execution result: illegal instruction](evidence/demonstration_results.png)

![Guest CPU diagnostics during Spectre troubleshooting](evidence/spectre_cpu_diagnostics.png)

![Kernel log showing the invalid-opcode error](evidence/spectre_error_log.png)

#### Follow-up investigation: CPU instruction compatibility

After the initial failure, additional read-only diagnostics were collected to distinguish a compilation or executable-format problem from a virtual CPU compatibility problem. The executable was present (approximately 17 KiB), and the `file` utility identified it as a dynamically linked, 64-bit x86-64 ELF position-independent executable. The kernel journal independently repeated the invalid-opcode exception. The optional `coredumpctl` utility was unavailable, so a core-dump analysis was not performed.

| Diagnostic | Observed result |
|---|---|
| Physical CPU | AMD FX-8310 |
| Guest CPU | QEMU Virtual CPU version 2.5+ (KVM) |
| Host logical CPUs advertising RDTSCP | 8 |
| Guest logical CPUs advertising RDTSCP | 0 of 2 |
| Static disassembly of executable | Two RDTSCP instructions |
| Kernel journal | `trap invalid opcode` |

RDTSCP is a processor timing instruction. Its presence in the executable and absence from the guest CPU feature list, despite its presence on the host, strongly indicate that a virtual CPU instruction compatibility issue caused the failure. This is a more specific explanation than the original runtime error alone. The results do not establish that active Spectre mitigations caused the crash. A successful rerun was not performed, and the exact faulting instruction was not independently verified through a debugger or core dump. No security protections were intentionally disabled as part of this investigation.

![Executable format, CPU feature list and kernel journal diagnostics](evidence/spectre_executable_diagnostics.png)

![Guest RDTSCP feature count and executable disassembly](evidence/spectre_instruction_diagnostics.png)

![Host RDTSCP feature count of eight](evidence/host_rdtscp_support.png)


### 3.4 Supporting cache-timing experiment

To investigate the timing principle underlying cache-related side channels, a separate C program measured dependent randomized accesses to memory allocated by the program itself. This was performed on the host Ubuntu computer using GCC 11.4.0. A randomized linked access order was constructed for each working set. The program warmed the array before timing 10 million dependent accesses with a monotonic clock. Five trials were performed for each size, and the median latency was calculated.

| Trial | 16 KiB (ns/access) | 64 MiB (ns/access) |
|---:|---:|---:|
| 1 | 2.57 | 80.72 |
| 2 | 1.14 | 74.65 |
| 3 | 1.14 | 74.46 |
| 4 | 1.14 | 75.31 |
| 5 | 1.13 | 74.33 |
| **Median** | **1.14** | **74.65** |

The ratio of median access latencies is:

```text
74.65 / 1.14 = 65.48
```

Using the rounded latencies printed by the program, the larger working set had approximately 65.5 times the median latency of the smaller working set. The 16 KiB array equals the reported nominal per-instance L1 data-cache capacity, though other data can compete for that cache, while the 64 MiB array exceeds the reported L3 cache capacity. The result is consistent with different memory hierarchy behavior. Cache capacity, address translation, CPU scheduling, and other system effects can all contribute to the measurements, so these timings should not be interpreted as exact isolated L1 or DRAM latencies.

This experiment demonstrates measurable memory-access timing differences. It does not demonstrate transient execution, a secret-dependent side channel, or successful Meltdown or Spectre exploitation.

![Supporting cache-timing results](evidence/cache_timing.webp)

Raw measurements: [cache_timing.txt](evidence/cache_timing.txt).

### 3.5 Overall experimental outcomes

| Experiment | Outcome |
|---|---|
| Host vulnerability diagnostics | Completed |
| Guest vulnerability diagnostics | Completed |
| Meltdown basic self-test | Successful; accessible sample string matched |
| Meltdown protected-memory disclosure | Not demonstrated |
| Spectre sample-text demonstration | Attempted; failed with illegal instruction |
| Spectre error investigation | Invalid opcode confirmed; missing guest RDTSCP support identified as the likely cause |
| Cache-timing experiment | Successful; five trials per working-set size |

## 4. Software and hardware mitigations

### 4.1 Software-level solutions

**Meltdown:** Kernel Page-Table Isolation (KPTI) reduces the exposure of kernel memory by separating most kernel mappings from user-space page tables. This helps prevent classic Meltdown from accessing sensitive kernel mappings during user-space execution on affected systems [4].

**Spectre:** Software mitigations depend on the variant. Bounds-check hardening and appropriately placed speculation barriers reduce exposure to variant 1. Retpolines and supported processor controls, such as IBRS and IBPB, help restrict unsafe indirect branch prediction for variant 2. Operating-system, compiler and microcode updates are important components of mitigation [3, 4].

### 4.2 Hardware-level solutions

For Meltdown, processor designs can ensure that unauthorized transient accesses do not forward protected data or produce observable secret-dependent effects before permission checks are resolved. For Spectre, hardware can restrict unsafe prediction behavior, isolate prediction state between security domains, and provide architectural controls that software can use to limit speculation. Hardware mitigations differ by processor generation and attack variant.

### 4.3 Performance considerations

Security protections can reduce some benefits of speculative execution or add overhead to system calls, context switching and indirect branches. The impact depends on the processor, workload and mitigation. Consequently, a mitigation should be evaluated in terms of both security and performance, rather than assuming a fixed overhead for all systems. The cache experiment in this report did not measure mitigation overhead.

## 5. Conclusion

An Ubuntu host and QEMU/KVM guest were successfully configured for this assignment. Host and guest diagnostics reported that classic Meltdown did not affect the processor and that Spectre mitigations were active. The Meltdown basic self-test returned its expected sample text, while the Spectre demonstration compiled but failed during execution with an invalid-opcode error. Follow-up CPU feature and executable diagnostics identified missing guest RDTSCP support as the likely cause of the Spectre crash, without establishing a successful rerun. The supporting cache experiment showed a substantial difference in measured access latency between small and large working sets.

The experiments highlight the dependence of transient-execution research on CPU architecture, guest CPU capabilities, operating-system protections and the memory hierarchy. They also illustrate the importance of distinguishing successful compilation, a successful self-test, and actual protected-memory disclosure. A compatible instructor-approved historical lab would be needed to investigate successful protected-memory attack demonstrations beyond the scope of the present results. All results reported here reflect the observed outcomes rather than assumed exploit success.

## References

1. M. Lipp et al., “Meltdown: Reading Kernel Memory from User Space,” 27th USENIX Security Symposium, 2018. <https://www.usenix.org/conference/usenixsecurity18/presentation/lipp>
2. P. Kocher et al., “Spectre Attacks: Exploiting Speculative Execution,” IEEE Symposium on Security and Privacy, 2019. <https://doi.org/10.1109/SP.2019.00002>
3. Linux Kernel Documentation, “Spectre Side Channels.” <https://www.kernel.org/doc/html/latest/admin-guide/hw-vuln/spectre.html>
4. Ubuntu Security, “Spectre and Meltdown.” <https://ubuntu.com/security/vulnerabilities/spectre-and-meltdown>
5. Course handout, *Experiments with meltdown and spectre attacks*, and course-provided Meltdown and Spectre demonstration repositories.
