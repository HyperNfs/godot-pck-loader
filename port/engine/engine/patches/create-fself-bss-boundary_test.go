package oelf

import (
	"debug/elf"
	"testing"
)

func TestRwDataCoversBssAlignmentGap(t *testing.T) {
	cases := []struct {
		name string
		bss  *elf.Section
		want uint64
	}{
		{"no bss", nil, 0x68},
		{"alignment gap", &elf.Section{SectionHeader: elf.SectionHeader{Name: ".bss", Addr: 0x8080, Size: 0x21}}, 0xa1},
		{"contiguous", &elf.Section{SectionHeader: elf.SectionHeader{Name: ".bss", Addr: 0x8068, Size: 0x20}}, 0x88},
		{"empty bss before data end", &elf.Section{SectionHeader: elf.SectionHeader{Name: ".bss", Addr: 0x8000}}, 0x68},
	}
	for _, tc := range cases {
		t.Run(tc.name, func(t *testing.T) {
			sections := []*elf.Section{
				{SectionHeader: elf.SectionHeader{Name: ".text", Offset: 0x4000}},
				{SectionHeader: elf.SectionHeader{Name: ".data.rel.ro", Offset: 0x8000, Addr: 0x4000, Size: 0x100}},
				{SectionHeader: elf.SectionHeader{Name: ".data.sce_process_param", Offset: 0xc000, Addr: 0x8000, Size: 0x50}},
				{SectionHeader: elf.SectionHeader{Name: ".data", Offset: 0xc050, Addr: 0x8050, Size: 0x18}},
			}
			if tc.bss != nil {
				sections = append(sections, tc.bss)
			}
			input := &elf.File{Sections: sections, Progs: []*elf.Prog{
				{ProgHeader: elf.ProgHeader{Type: elf.PT_GNU_RELRO, Flags: elf.PF_R, Off: 0x8000, Vaddr: 0x4000, Memsz: 0x4000}},
				{ProgHeader: elf.ProgHeader{Type: elf.PT_LOAD, Flags: elf.PF_R | elf.PF_W, Off: 0xc000, Vaddr: 0x8000, Filesz: 0x68, Memsz: tc.want}},
			}}
			output := &OrbisElf{ElfToConvert: input}
			if err := output.GenerateProgramHeaders(); err != nil {
				t.Fatal(err)
			}
			for _, p := range output.ProgramHeaders {
				if p.Type == elf.PT_LOAD && p.Flags == elf.PF_R|elf.PF_W {
					if p.Memsz != tc.want {
						t.Fatalf("RW Memsz=%#x, want %#x: BSS padding must be included", p.Memsz, tc.want)
					}
					return
				}
			}
			t.Fatal("missing RW load")
		})
	}
}
