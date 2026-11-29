#!/usr/bin/env python3

import torch
import paragram

def main():

    if (not torch.cuda.is_available()):
        print("CUDA is not available. Please check your PyTorch installation.")
        return
    else:
        print("CUDA is available. Proceeding with Paragram model loading.")
    pass


if __name__ == "__main__":
    main()
