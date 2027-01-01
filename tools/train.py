import numpy as np 
import torch
from torch import nn

record = np.dtype([
    ("occupied", "<u8"), ("pieces", "<u1", 16), ("score", "<i2"), ("result", "u1"),("turn", "u1"),("unused", "u1",4)
])

parts = [np.fromfile(f"selfplay/gen{g}.bin", dtype=record) for g in (4, 3, 2, 1)]
train = np.concatenate([p[:int(len(p) * 0.95)] for p in parts])
test = parts[0][int(len(parts[0]) * 0.95):] 

def to_inputs(batch):
    occ = np.unpackbits(batch["occupied"].copy().view(np.uint8).reshape(-1, 8),
                        axis=1, bitorder="little").astype(int)
    row, sq = np.nonzero(occ)
    n = (occ.cumsum(axis=1) - 1)[row, sq] 
    code = batch["pieces"][row, n // 2] >> (4 * (n % 2)) & 15
    piece, color, turn = code & 7, code >> 3, batch["turn"][row]
    sq = np.where(turn == 0, sq ^ 56, sq)
    x = np.zeros((len(batch), 768), dtype=np.float32)
    x[row, 384 * (color != turn) + 64 * piece + sq] = 1
    return x

MIX, SCALE, BATCH = 0.7, 195, 16000

def to_target(batch):
    score = torch.from_numpy(batch["score"].astype(np.float32))
    result = torch.from_numpy(batch["result"].astype(np.float32)) / 2
    return MIX * torch.sigmoid(score / SCALE) + (1 - MIX) * result

class Net(nn.Module):
    def __init__(self):
        super().__init__()
        self.hidden = nn.Linear(768, 128)
        self.output = nn.Linear(128,1)

    def forward(self, x):
        x = torch.clamp(self.hidden(x), 0, 1)
        return self.output(x).squeeze(1)

net = Net()
opt = torch.optim.Adam(net.parameters(), lr=0.001)

def error(batch):
    guess = torch.sigmoid(net(torch.from_numpy(to_inputs(batch))))
    return ((guess - to_target(batch)) **2).mean()

for epoch in range(30):
    order = np.random.permutation(len(train))
    for i in range(0, len(order), BATCH):
        loss = error(train[order[i:i + BATCH]])
        opt.zero_grad()
        loss.backward()
        opt.step()

    with torch.no_grad():
        chunks = [test[i:i + BATCH] for i in range(0, len(test), BATCH)]
        test_error = sum(error(c).item() * len(c) for c in chunks) / len(test)
    print(epoch + 1, test_error)
    torch.save(net.state_dict(), "selfplay/net.pt")

    
