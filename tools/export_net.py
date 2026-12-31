import torch

w = torch.load("selfplay/net.pt")
with open("selfplay/net.bin", "wb") as f:
    for t in (w["hidden.weight"].T, w["hidden.bias"],
              w["output.weight"], w["output.bias"]):
        f.write(t.numpy().tobytes())