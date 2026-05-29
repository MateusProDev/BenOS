/* BenOS - VirtIO Network Driver
 * Implements virtio-net driver for QEMU network support
 */

#include "benos.h"

/* ==================== VIRTIO DEVICE STRUCTURES ==================== */
#define VIRTIO_PCI_VENDOR 0x1AF4
#define VIRTIO_PCI_DEVICE_NET 0x1000

/* VirtIO MMIO offsets (for MMIO virtio) */
#define VIRTIO_MMIO_MAGIC_VALUE 0x000
#define VIRTIO_MMIO_VERSION 0x004
#define VIRTIO_MMIO_DEVICE_ID 0x008
#define VIRTIO_MMIO_VENDOR_ID 0x00C
#define VIRTIO_MMIO_DEVICE_FEATURES 0x010
#define VIRTIO_MMIO_DRIVER_FEATURES 0x020
#define VIRTIO_MMIO_GUEST_PAGE_SIZE 0x028
#define VIRTIO_MMIO_QUEUE_SEL 0x030
#define VIRTIO_MMIO_QUEUE_NUM_MAX 0x034
#define VIRTIO_MMIO_QUEUE_NUM 0x038
#define VIRTIO_MMIO_QUEUE_ALIGN 0x03C
#define VIRTIO_MMIO_QUEUE_PFN 0x040
#define VIRTIO_MMIO_QUEUE_READY 0x044
#define VIRTIO_MMIO_QUEUE_NOTIFY 0x050
#define VIRTIO_MMIO_INTERRUPT_STATUS 0x060
#define VIRTIO_MMIO_INTERRUPT_ACK 0x064
#define VIRTIO_MMIO_STATUS 0x070

/* VirtIO status bits */
#define VIRTIO_STATUS_ACKNOWLEDGE 0x01
#define VIRTIO_STATUS_DRIVER 0x02
#define VIRTIO_STATUS_DRIVER_OK 0x04
#define VIRTIO_STATUS_FEATURES_OK 0x08
#define VIRTIO_STATUS_DEVICE_NEEDS_RESET 0x40
#define VIRTIO_STATUS_FAILED 0x80

/* VirtIO network device features */
#define VIRTIO_NET_F_CSUM 0x0001
#define VIRTIO_NET_F_GUEST_CSUM 0x0002
#define VIRTIO_NET_F_MAC 0x0020
#define VIRTIO_NET_F_GSO 0x0004
#define VIRTIO_NET_F_GUEST_TSO4 0x0008
#define VIRTIO_NET_F_GUEST_TSO6 0x0010
#define VIRTIO_NET_F_HOST_TSO4 0x0040
#define VIRTIO_NET_F_HOST_TSO6 0x0080
#define VIRTIO_NET_F_HOST_ECN 0x0100

/* VirtIO queue descriptor */
typedef struct {
    uint64_t addr;
    uint32_t len;
    uint16_t flags;
    uint16_t next;
} __attribute__((packed)) virtq_desc_t;

/* VirtIO queue */
typedef struct {
    uint16_t flags;
    uint16_t idx;
    uint16_t ring[];
} __attribute__((packed)) virtq_avail_t;

/* VirtIO used ring */
typedef struct {
    uint16_t flags;
    uint16_t idx;
    struct {
        uint32_t id;
        uint32_t len;
    } ring[];
} __attribute__((packed)) virtq_used_t;

/* VirtIO queue structure */
typedef struct {
    virtq_desc_t* descriptors;
    virtq_avail_t* available;
    virtq_used_t* used;
    uint16_t queue_size;
    uint32_t pfn;
} virtq_t;

/* VirtIO network device */
typedef struct {
    uint64_t mmio_base;
    uint8_t mac[6];
    virtq_t rx_queue;
    virtq_t tx_queue;
    int initialized;
} virtio_net_t;

static virtio_net_t virtio_net = {0, {0}, {0}, {0}, 0};

/* ==================== MMIO ACCESS ==================== */
static uint32_t virtio_read32(uint64_t offset) {
    if (!virtio_net.mmio_base) return 0;
    return *(volatile uint32_t*)(virtio_net.mmio_base + offset);
}

static void virtio_write32(uint64_t offset, uint32_t value) {
    if (!virtio_net.mmio_base) return;
    *(volatile uint32_t*)(virtio_net.mmio_base + offset) = value;
}

/* ==================== VIRTIO INITIALIZATION ==================== */
/* Initialize virtio queue */
static int virtio_init_queue(virtq_t* queue, uint16_t queue_size) {
    /* Allocate memory for descriptors */
    uint64_t desc_size = queue_size * sizeof(virtq_desc_t);
    queue->descriptors = (virtq_desc_t*)0x10000000; /* Placeholder - need proper allocation */
    
    /* Allocate memory for available ring */
    uint64_t avail_size = sizeof(virtq_avail_t) + queue_size * sizeof(uint16_t);
    queue->available = (virtq_avail_t*)0x11000000; /* Placeholder */
    
    /* Allocate memory for used ring */
    uint64_t used_size = sizeof(virtq_used_t) + queue_size * sizeof(struct { uint32_t id; uint32_t len; });
    queue->used = (virtq_used_t*)0x12000000; /* Placeholder */
    
    queue->queue_size = queue_size;
    
    return 0;
}

/* Initialize virtio network device */
int virtio_net_init(void) {
    /* Scan PCI for virtio-net device (simplified - assumes MMIO virtio) */
    /* In real implementation, would scan PCI bus */
    
    /* For QEMU with virtio-mmio, device is at fixed address */
    /* This is a placeholder - real implementation needs proper PCI/MMIO scanning */
    virtio_net.mmio_base = 0x10001000; /* Typical virtio-mmio address */
    
    /* Check magic value */
    uint32_t magic = virtio_read32(VIRTIO_MMIO_MAGIC_VALUE);
    if (magic != 0x74726976) { /* "virt" */
        return -1; /* Not a virtio device */
    }
    
    /* Check version */
    uint32_t version = virtio_read32(VIRTIO_MMIO_VERSION);
    if (version < 1 || version > 2) {
        return -1; /* Unsupported version */
    }
    
    /* Check device ID */
    uint32_t device_id = virtio_read32(VIRTIO_MMIO_DEVICE_ID);
    if (device_id != 1) { /* Network device */
        return -1; /* Not a network device */
    }
    
    /* Reset device */
    virtio_write32(VIRTIO_MMIO_STATUS, 0);
    
    /* Set ACKNOWLEDGE status */
    virtio_write32(VIRTIO_MMIO_STATUS, VIRTIO_STATUS_ACKNOWLEDGE);
    
    /* Set DRIVER status */
    virtio_write32(VIRTIO_MMIO_STATUS, VIRTIO_STATUS_ACKNOWLEDGE | VIRTIO_STATUS_DRIVER);
    
    /* Read device features */
    uint32_t features = virtio_read32(VIRTIO_MMIO_DEVICE_FEATURES);
    
    /* Select features we support */
    uint32_t driver_features = 0;
    if (features & VIRTIO_NET_F_MAC) {
        driver_features |= VIRTIO_NET_F_MAC;
    }
    
    virtio_write32(VIRTIO_MMIO_DRIVER_FEATURES, driver_features);
    
    /* Set FEATURES_OK status */
    virtio_write32(VIRTIO_MMIO_STATUS, 
                   VIRTIO_STATUS_ACKNOWLEDGE | VIRTIO_STATUS_DRIVER | VIRTIO_STATUS_FEATURES_OK);
    
    /* Check if device accepted features */
    if (!(virtio_read32(VIRTIO_MMIO_STATUS) & VIRTIO_STATUS_FEATURES_OK)) {
        return -1; /* Features not accepted */
    }
    
    /* Set guest page size */
    virtio_write32(VIRTIO_MMIO_GUEST_PAGE_SIZE, 4096);
    
    /* Initialize RX queue */
    virtio_write32(VIRTIO_MMIO_QUEUE_SEL, 0);
    uint32_t queue_num_max = virtio_read32(VIRTIO_MMIO_QUEUE_NUM_MAX);
    virtio_write32(VIRTIO_MMIO_QUEUE_NUM, 256); /* Use 256 descriptors */
    virtio_write32(VIRTIO_MMIO_QUEUE_ALIGN, 4096);
    
    if (virtio_init_queue(&virtio_net.rx_queue, 256) < 0) {
        return -1;
    }
    
    virtio_write32(VIRTIO_MMIO_QUEUE_PFN, virtio_net.rx_queue.pfn);
    virtio_write32(VIRTIO_MMIO_QUEUE_READY, 1);
    
    /* Initialize TX queue */
    virtio_write32(VIRTIO_MMIO_QUEUE_SEL, 1);
    virtio_write32(VIRTIO_MMIO_QUEUE_NUM, 256);
    virtio_write32(VIRTIO_MMIO_QUEUE_ALIGN, 4096);
    
    if (virtio_init_queue(&virtio_net.tx_queue, 256) < 0) {
        return -1;
    }
    
    virtio_write32(VIRTIO_MMIO_QUEUE_PFN, virtio_net.tx_queue.pfn);
    virtio_write32(VIRTIO_MMIO_QUEUE_READY, 1);
    
    /* Read MAC address if available */
    if (driver_features & VIRTIO_NET_F_MAC) {
        /* MAC address is in device-specific configuration */
        /* For virtio-net, it's at offset 0 in config space */
        uint32_t mac_low = virtio_read32(0x100);
        uint32_t mac_high = virtio_read32(0x104);
        
        virtio_net.mac[0] = mac_low & 0xFF;
        virtio_net.mac[1] = (mac_low >> 8) & 0xFF;
        virtio_net.mac[2] = (mac_low >> 16) & 0xFF;
        virtio_net.mac[3] = (mac_low >> 24) & 0xFF;
        virtio_net.mac[4] = mac_high & 0xFF;
        virtio_net.mac[5] = (mac_high >> 8) & 0xFF;
    }
    
    /* Set DRIVER_OK status */
    virtio_write32(VIRTIO_MMIO_STATUS, 
                   VIRTIO_STATUS_ACKNOWLEDGE | VIRTIO_STATUS_DRIVER | 
                   VIRTIO_STATUS_FEATURES_OK | VIRTIO_STATUS_DRIVER_OK);
    
    virtio_net.initialized = 1;
    
    return 0;
}

/* ==================== PACKET TRANSMISSION ==================== */
/* Send packet via virtio-net */
int virtio_net_send(const uint8_t* data, uint32_t len) {
    if (!virtio_net.initialized) return -1;
    
    /* Get next available descriptor */
    uint16_t desc_idx = virtio_net.tx_queue.available->idx;
    
    /* Set up descriptor */
    virtio_net.tx_queue.descriptors[desc_idx].addr = (uint64_t)data;
    virtio_net.tx_queue.descriptors[desc_idx].len = len;
    virtio_net.tx_queue.descriptors[desc_idx].flags = 0; /* No next descriptor */
    
    /* Add to available ring */
    virtio_net.tx_queue.available->ring[desc_idx % virtio_net.tx_queue.queue_size] = desc_idx;
    virtio_net.tx_queue.available->idx++;
    
    /* Notify device */
    virtio_write32(VIRTIO_MMIO_QUEUE_NOTIFY, 1); /* TX queue */
    
    return len;
}

/* ==================== PACKET RECEPTION ==================== */
/* Receive packet from virtio-net */
int virtio_net_recv(uint8_t* data, uint32_t max_len) {
    if (!virtio_net.initialized) return -1;
    
    /* Check if packets available */
    if (virtio_net.rx_queue.used->idx == virtio_net.rx_queue.available->idx) {
        return 0; /* No packets available */
    }
    
    /* Get packet from used ring */
    uint16_t used_idx = virtio_net.rx_queue.used->idx;
    uint32_t desc_idx = virtio_net.rx_queue.used->ring[used_idx].id;
    uint32_t len = virtio_net.rx_queue.used->ring[used_idx].len;
    
    /* Copy packet data */
    if (len > max_len) len = max_len;
    memcpy(data, (void*)virtio_net.rx_queue.descriptors[desc_idx].addr, len);
    
    /* Update used index */
    virtio_net.rx_queue.used->idx++;
    
    /* Return descriptor to available ring */
    virtio_net.rx_queue.available->ring[desc_idx % virtio_net.rx_queue.queue_size] = desc_idx;
    virtio_net.rx_queue.available->idx++;
    
    /* Notify device */
    virtio_write32(VIRTIO_MMIO_QUEUE_NOTIFY, 0); /* RX queue */
    
    return len;
}

/* Get MAC address */
void virtio_net_get_mac(uint8_t mac[6]) {
    memcpy(mac, virtio_net.mac, 6);
}

/* Check if device is initialized */
int virtio_net_is_initialized(void) {
    return virtio_net.initialized;
}
