#include <stdint.h>
#include "heap.h"
#include "vmspace.h"
#include "per_cpu.h"
/************************************
* AVL Tree                          *
*************************************
 This is used to maintain a map of
 virtual memory and to search for 
 free areas in a given virtual memory
 space. */

static int max(int a, int b);

static int height(VM_SPACE_NODE* node) {
	if (node == NULL) {
		return 0;
	}
	else { 
		return node->height; 
	}
}

static int max(int a, int b) {
	return (a > b) ? a : b;
}

static VM_SPACE_NODE* AvlNewNode(void* address, uint64_t length) {
	VM_SPACE_NODE* node = (VM_SPACE_NODE*)MmHeapAlloc(sizeof(VM_SPACE_NODE));
	node->base = address;
	node->length = length;
	node->left = NULL;
	node->right = NULL;
	node->height = 1;
	return node;
}

static VM_SPACE_NODE* AvlRotateRight(VM_SPACE_NODE* y) {
	VM_SPACE_NODE* x = y->left;
	VM_SPACE_NODE* T2 = x->right;

	x->right = y;
	y->left = T2;

	y->height = max(height(y->left), height(y->right)) + 1;
	x->height = max(height(x->left), height(x->right)) + 1;

	return x;
}

static VM_SPACE_NODE* AvlRotateLeft(VM_SPACE_NODE* x) {
	VM_SPACE_NODE* y = x->right;
	VM_SPACE_NODE* T2 = y->left;

	y->left = x;
	x->right = T2;

	x->height = max(height(x->left), height(x->right)) + 1;
	y->height = max(height(y->left), height(y->right)) + 1;

	return y;
}

static int AvlGetBalance(VM_SPACE_NODE* node) {
	if (node == NULL) {
		return 0;
	}
	else {
		return height(node->left) - height(node->right);
	}
}

static VM_SPACE_NODE* AvlInsertNode(VM_SPACE_NODE* node, void* baseaddress, uint64_t length) {
	uint64_t baseaddress_AsUint = (uint64_t) baseaddress;

	if (node == NULL) {
		return AvlNewNode(baseaddress, length);
	}

	/* This is a range tree so the less than (left) case is the same
	   as a normal tree, but the greater than (right) case takes into
	   account the size of this node's VA range.
	*/
	if (baseaddress_AsUint < ((uint64_t)node->base)) {
		node->left = AvlInsertNode(node->left, baseaddress, length);
	}
	else if (baseaddress_AsUint > ((uint64_t)node->base) + (node->length * 4096)) { // VA length is in pages
		node->right = AvlInsertNode(node->right, baseaddress, length);
	}
	else {
		return node; // we should really panic() here as this means memory management 
		             // has tried to map two things in the same place.
	}

	node->height = 1 + max(height(node->left), height(node->right));
	int balance = AvlGetBalance(node);
	if (balance > 1 && baseaddress_AsUint < ((uint64_t)node->left->base)) {
		return AvlRotateRight(node);
	}
	if (balance < -1 && baseaddress_AsUint > ((uint64_t)node->right->base) + (node->right->length * 4096)) {
		return AvlRotateLeft(node);
	}
	if (balance > 1 && baseaddress_AsUint > ((uint64_t)node->left->base) + (node->left->length * 4096)) {
		node->left = AvlRotateLeft(node->left);
		return AvlRotateRight(node);
	}
	if (balance < -1 && baseaddress_AsUint < ((uint64_t)node->right->base)) {
		node->right = AvlRotateRight(node->right);
		return AvlRotateLeft(node);
	}

	return node;
}

VM_SPACE_NODE* AvlMinValueNode(VM_SPACE_NODE* node) {
	VM_SPACE_NODE* current = node;

	while (current->left != NULL) {
		current = current->left;
	}

	return current;
}

VM_SPACE_NODE* AvlDeleteNode(VM_SPACE_NODE* node, void* baseaddress) {
	uint64_t baseaddressAsUint = (uint64_t)baseaddress;
	if (node == NULL) {
		return node;
	}
	
	if (baseaddressAsUint < ((uint64_t)node->base)) {
		node->left = AvlDeleteNode(node->left, baseaddress);
	}
	else if (baseaddressAsUint > ((uint64_t)node->base) + (node->length * 4096)) {
		node->right = AvlDeleteNode(node->right, baseaddress);
	}
	else {
		if ((node->left == NULL) || (node->right == NULL)) {
			VM_SPACE_NODE* temp = node->left ? node->left : node->right;
			if (temp == NULL) {
				temp = node;
				node = NULL;
			}
			else {
				*node = *temp;
				MmHeapFree(temp);
			}
		}
		else {
			VM_SPACE_NODE* temp = AvlMinValueNode(node->right);
			node->base = temp->base;
			node->length = temp->length;

			node->right = AvlDeleteNode(node->right, temp->base);
		}
	}
	if (node == NULL) {
		return node;
	}

	node->height = 1 + max(height(node->left), height(node->right));
	int balance = AvlGetBalance(node);
	if (balance > 1 && AvlGetBalance(node->left) >= 0) {
		return AvlRotateRight(node);
	}
	if (balance > 1 && AvlGetBalance(node->left) < 0) {
		node->left = AvlRotateLeft(node->left);
		return AvlRotateRight(node);
	}
	if (balance < -1 && AvlGetBalance(node->right) <= 0) {
		return AvlRotateLeft(node);
	}
	if (balance < -1 && AvlGetBalance(node->right) > 0) {
		node->right = AvlRotateRight(node->right);
		return AvlRotateLeft(node);
	}

	return node;
}

VM_SPACE_NODE* AvlSearch(VM_SPACE_NODE* node,void* address) {
	uint64_t addressAsUint = (uint64_t) address;
	if (node == NULL) {
		return NULL;
	}
	if (addressAsUint < ((uint64_t)node->base)) {
		return AvlSearch(node->left, address);
	}
	if (addressAsUint > ((uint64_t)node->base) + (node->length * 4096)) {
		return AvlSearch(node->right, address);
	}

	return node;
}

/* we need some per-cpu data structure holding a pointer to the
current Virtual Memory Space. */
void VmSpaceAllocRange(void* base, uint64_t numberOfPages) {
	KePerCpuData->currentVmSpace = AvlInsertNode(KePerCpuData->currentVmSpace, base, numberOfPages);
}

/* This allocates a virtual memory range with the
   base address chosen dynamically using the 
   AVL tree previously constructed.

   This only reserves a range of virtual memory.
   It does NOT make any changes to the page tables.

   For this to work correctly all virtual memory space
   allocations must have been previously
   reserved with VmSpaceAllocRange on start up.
*/
void *VmSpaceAlloc(uint64_t numberOfPages,uint8_t user) {
	if (user) {
		uint64_t baseAddress = 0x10000; // There is a 64Kb no allocate region at the bottom of virtual address space. 
		VM_SPACE_NODE* RangeTreeNode = NULL;
		while (baseAddress < 0x7FFFFFFFFFFFFFFF) {
			RangeTreeNode = AvlSearch(KePerCpuData->currentVmSpace, (void*)baseAddress);
			if (RangeTreeNode == NULL) { // region is available 
				// now we need to check that this allocation will fit.
				RangeTreeNode = AvlSearch(KePerCpuData->currentVmSpace, (void*)(baseAddress + (numberOfPages * 4096)-1));
				if (RangeTreeNode == NULL) {
					break;
				}
			}
			baseAddress += 0x1000;
		}
		if (baseAddress == 0x7FFFFFFFFFFFFFFF) {
			return NULL; // This should not happen.
		}
		else {
			VmSpaceAllocRange((void*) baseAddress, numberOfPages);
			return (void*) baseAddress;
		}
	}
	else {
		uint64_t baseAddress = 0xFFFF800000000000;
		VM_SPACE_NODE* RangeTreeNode = NULL;
		while (baseAddress < 0xFFFFFFFFFFFFFFFF) {
			RangeTreeNode = AvlSearch(KePerCpuData->currentVmSpace, (void*)baseAddress);
			if (RangeTreeNode == NULL) {
				// now we need to check that this allocation will fit.
				RangeTreeNode = AvlSearch(KePerCpuData->currentVmSpace, (void*) (baseAddress + (numberOfPages * 4096) - 1));
				if (RangeTreeNode == NULL) {
					break;
				}
			}
			baseAddress += 0x1000;
		}
		if (baseAddress == 0xFFFFFFFFFFFFFFFF) {
			return NULL; // This should not happen.
		}
		else {
			VmSpaceAllocRange((void*)baseAddress, numberOfPages);
			return (void*)baseAddress;
		}
	}
}