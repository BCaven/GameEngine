#!/usr/bin/env python3

import torch
import paragram
import numpy as np
import struct

def test_api_function(arg1: int, arg2: int) -> bool:
    if (arg1 == arg2): return True
    return False

def as_float_array(tensor : torch.Tensor) -> list[float]:
    return tensor.detach().to(
        device="cpu", dtype=torch.float32
    ).contiguous().numpy().tolist()

"""
Things we need:
- points
- adjacency
- offsets

Build graph from file of points and output a file containing that graph

"""
def convertToGraph(filepath: str):
    pass

def writeToFile(filepath: str, points: torch.Tensor, diagram: paragram.Diagram) -> None:
    status = diagram.status.detach().to("cpu")
    bad_status = status != 0
    if bad_status.any().item():
        status_names = {
            1: "plane_overflow",
            2: "vertex_overflow",
            3: "empty_cell",
            4: "security_radius_not_reached",
            5: "inconsistent_boundary",
        }
        codes, counts = torch.unique(status[bad_status], return_counts=True)
        summary = {
            status_names.get(int(code), f"unknown_status_{int(code)}"): int(count)
            for code, count in zip(codes.tolist(), counts.tolist())
        }
        bad_indices = torch.nonzero(bad_status, as_tuple=False).flatten()[:10].tolist()
        raise ValueError(
            f"Paragram reported unsuccessful cells: {summary}; "
            f"first point indices: {bad_indices}"
        )

    points_np = points.detach().to("cpu").contiguous().numpy().astype("<f4", copy=False)
    adjacency_np = diagram.adjacency.detach().to("cpu").contiguous().numpy()
    offsets_np = diagram.offsets.detach().to("cpu").contiguous().numpy()

    num_points = points_np.shape[0]
    num_edges = adjacency_np.size

    if points_np.shape != (num_points, 3) or offsets_np.size != num_points + 1:
        raise ValueError("Unexpected Voronoi array shapes")
    if int(offsets_np[-1]) != num_edges:
        raise ValueError("CSR offsets do not match adjacency length")
    if adjacency_np.size and (np.any(adjacency_np < 0) or np.any(adjacency_np >= num_points)):
        raise ValueError("Adjacency contains invalid point index")

    offsets_np = offsets_np.astype("<u4", copy=False)
    adjacency_np = adjacency_np.astype("<u4", copy=False)

    with open(filepath, "wb") as f:
        f.write(struct.pack("<8sIQQ", b"VORO3D\0\0", 1, num_points, num_edges))
        points_np.tofile(f)
        offsets_np.tofile(f)
        adjacency_np.tofile(f)

def buildFromFile(filePath: str):
    points = torch.rand(100, 3, device="cuda", dtype=torch.float32) * 10 

    voronoi = paragram.voronoi_diagram(points)

    print(voronoi.adjacency.shape, voronoi.offsets.shape, voronoi.status.shape)
    writeToFile(filePath, points, voronoi)
    pass



def main():
    if (not torch.cuda.is_available()):
        print("CUDA is not available. Please check your PyTorch installation.")
        return
    else:
        print("CUDA is available. Proceeding with Paragram model loading.")
        buildFromFile("example_voronoi.bvgf")


if __name__ == "__main__":
    main()
