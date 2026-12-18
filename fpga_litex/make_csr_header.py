import json

if __name__ == "__main__":
    print("----------------------------------------------")
    print("making csr address header file")
    file = open("build/redpitaya/csr.json", "rb")
    csr_info = json.load(file)
    file.close()

    header_file = ""
    for csr_base in csr_info["csr_bases"]:
        header_file += f"#define {csr_base.upper()}_ADDR {hex(csr_info["csr_bases"][csr_base])}\n"

    with open("firmware/csr.h", "w") as file:
        print("writing header file")
        file.write(header_file)
    print("----------------------------------------------")
