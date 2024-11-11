
[PYTHON]
def ttm_populate_and_map_pages(dev, tt):
    r = 0
    for i in range(tt.ttm.num_pages):
        p = tt.ttm.pages[i]
        num_pages = 1
        while (j + 1) < tt.ttm.num_pages and p == tt.ttm.pages[j + 1]:
            num_pages += 1
            j += 1
        tt.dma_address[i] = dma_map_page(dev, p, 0, num_pages * PAGE_SIZE, DMA_BIDIRECTIONAL)
        if dma_mapping_error(dev, tt.dma_address[i]):
            while i--:
                dma_unmap_page(dev, tt.dma_address[i], PAGE_SIZE, DMA_BIDIRECTIONAL)
                tt.dma_address[i] = 0
            ttm_pool_unpopulate(&tt.ttm)
            return -EFAULT
        for j in range(1, num_pages):
            tt.dma_address[i + j] = tt.dma_address[i] + PAGE_SIZE * j
    return r
EXPORT_SYMBOL(ttm_populate_and_map_pages)

def ttm_unmap_and_unpopulate_pages(dev, tt):
    for i in range(tt.ttm.num_pages):
        if not tt.dma_address[i] or not tt.ttm.pages[i]:
            continue
        dma_unmap_page(dev, tt.dma_address[i], PAGE_SIZE, DMA_BIDIRECTIONAL)
    ttm_pool_unpopulate(&tt.ttm)
EXPORT_SYMBOL(ttm_unmap_and_unpopulate_pages)

def ttm_page_alloc_debugfs(m, data):
    if not _manager:
        seq_printf(m, "No pool allocator running.\n")
        return 0
    for p in range(_manager.pools):
        h = ["pool", "refills", "pages freed", "size"]
        seq_printf(m, "%7s %12s %13s %8s\n",
                   h[0], h[1], h[2], h[3])
EXPORT_SYMBOL(ttm_page_alloc_debugfs)
[/PYTHON]
